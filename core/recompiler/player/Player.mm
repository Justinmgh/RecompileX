#import <UIKit/UIKit.h>

#include <crt_externs.h>
#include <dlfcn.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <vector>

namespace {

using GuestEntry = void (*)(void*);
using StartGuest = void (*)(void (*)(void*, void*), void*);
using EnterGuestMainStack = void (*)(void*, GuestEntry);

int processArgumentCount = 0;
char** processArguments = nullptr;
std::vector<std::uint64_t> guestArguments;
GuestEntry guestEntry = nullptr;
EnterGuestMainStack enterGuestMainStack = nullptr;

bool IsDirectory(NSString* path) {
    BOOL directory = NO;
    return [[NSFileManager defaultManager] fileExistsAtPath:path isDirectory:&directory] && directory;
}

void RedirectOutput(NSString* path) {
    if (std::freopen(path.fileSystemRepresentation, "w", stderr) == nullptr) return;
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    if (dup2(fileno(stderr), fileno(stdout)) >= 0) std::setvbuf(stdout, nullptr, _IOLBF, 0);
}

void BuildGuestArguments() {
    guestArguments.push_back(static_cast<std::uint64_t>(processArgumentCount));
    for (int index = 0; index < processArgumentCount; ++index) guestArguments.push_back(reinterpret_cast<std::uint64_t>(processArguments[index]));
    guestArguments.push_back(0);
    for (char** variable = *_NSGetEnviron(); variable != nullptr && *variable != nullptr; ++variable) guestArguments.push_back(reinterpret_cast<std::uint64_t>(*variable));
    guestArguments.push_back(0);
}

void RunGuest(void* block, void*) {
    try {
        enterGuestMainStack(block, guestEntry);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "player: the game stopped: %s\n", error.what());
    }
    std::abort();
}

}

@interface RxPlayerDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow* window;
@property(nonatomic, strong) UILabel* status;
@end

@implementation RxPlayerDelegate

- (BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)options {
    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    UIViewController* controller = [[UIViewController alloc] init];
    controller.view.backgroundColor = UIColor.blackColor;
    self.status = [[UILabel alloc] initWithFrame:CGRectInset(controller.view.bounds, 24, 24)];
    self.status.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.status.numberOfLines = 0;
    self.status.textAlignment = NSTextAlignmentCenter;
    self.status.textColor = UIColor.whiteColor;
    self.status.text = @"Starting the game";
    [controller.view addSubview:self.status];
    self.window.rootViewController = controller;
    [self.window makeKeyAndVisible];
    [self performSelector:@selector(startGame) withObject:nil afterDelay:0.0];
    return YES;
}

- (void)report:(NSString*)message {
    std::fprintf(stderr, "player: %s\n", message.UTF8String);
    self.status.text = message;
}

- (void)startGame {
    NSString* documents = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
    RedirectOutput([documents stringByAppendingPathComponent:@"player.log"]);
    NSString* frameworks = NSBundle.mainBundle.privateFrameworksPath;
    NSString* game = [frameworks stringByAppendingPathComponent:@"Game.dylib"];
    NSString* vulkan = [frameworks stringByAppendingPathComponent:@"libMoltenVK.dylib"];
    if (!IsDirectory([documents stringByAppendingPathComponent:@"app0"])) {
        [self report:@"Copy the game's data folder into this app's Documents folder, name it app0, and open the app again."];
        return;
    }
    if (![[NSFileManager defaultManager] fileExistsAtPath:game]) {
        [self report:@"This player has no game library. Add Game.dylib to its Frameworks folder."];
        return;
    }
    setenv("ANYPS5_VULKAN_LIBRARY", vulkan.fileSystemRepresentation, 1);
    setenv("SDL_VULKAN_LIBRARY", vulkan.fileSystemRepresentation, 1);
    if (chdir(documents.fileSystemRepresentation) != 0) {
        [self report:@"Cannot open the Documents folder."];
        return;
    }
    void* handle = dlopen(game.fileSystemRepresentation, RTLD_NOW | RTLD_GLOBAL);
    if (handle == nullptr) {
        [self report:[NSString stringWithFormat:@"Cannot load the game library: %s", dlerror()]];
        return;
    }
    const auto* base = static_cast<const std::uint64_t*>(dlsym(handle, "rx_module_base"));
    const auto* entry = static_cast<const std::uint64_t*>(dlsym(handle, "rx_guest_entry"));
    const auto start = reinterpret_cast<StartGuest>(dlsym(RTLD_DEFAULT, "Aps5StartGuest_nid_no_patch"));
    enterGuestMainStack = reinterpret_cast<EnterGuestMainStack>(dlsym(RTLD_DEFAULT, "EnterGuestMainStack_nid_no_patch"));
    if (base == nullptr || entry == nullptr || start == nullptr || enterGuestMainStack == nullptr) {
        [self report:@"The game library or the system libraries are missing the start functions."];
        return;
    }
    guestEntry = reinterpret_cast<GuestEntry>(*base + *entry);
    BuildGuestArguments();
    std::fprintf(stderr, "player: starting the game at %#llx\n", static_cast<unsigned long long>(*base + *entry));
    start(RunGuest, guestArguments.data());
}

@end

int main(int argc, char** argv) {
    processArgumentCount = argc;
    processArguments = argv;
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([RxPlayerDelegate class]));
    }
}
