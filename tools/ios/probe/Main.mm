#import <UIKit/UIKit.h>
#import <TargetConditionals.h>
#include "Probe.hpp"
#include <dlfcn.h>
#include <cstdlib>
#include <exception>

#if TARGET_OS_SIMULATOR || !defined(__arm64__)
#error RxProbe requires a physical ARM64 iOS device
#endif

@interface ProbeDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow* window;
@property(nonatomic, strong) UILabel* status;
@property(nonatomic, strong) NSURL* record;
@end

@implementation ProbeDelegate

- (void)report:(NSString*)stage {
    self.status.text = stage;
    [stage writeToURL:self.record atomically:YES encoding:NSUTF8StringEncoding error:nullptr];
    NSLog(@"RxProbe %@", stage);
}

- (void)runProbe {
    const auto challenge = static_cast<std::uint16_t>(1 + arc4random_uniform(65535));
    NSURL* file = [[NSURL fileURLWithPath:NSTemporaryDirectory() isDirectory:YES]
        URLByAppendingPathComponent:[NSUUID.UUID.UUIDString stringByAppendingString:@".dylib"]];
    [self report:[NSString stringWithFormat:@"Generating on device. Expected %u.", static_cast<unsigned>(challenge)]];
    try {
        const auto image = BuildProbe(challenge);
        NSData* bytes = [NSData dataWithBytes:image.data() length:image.size()];
        NSError* error = nil;
        if (![bytes writeToURL:file options:NSDataWritingAtomic error:&error]) {
            [self report:[@"Write failed. " stringByAppendingString:error.localizedDescription]];
            return;
        }
    } catch (const std::exception& error) {
        [self report:[NSString stringWithFormat:@"Generation failed. %s", error.what()]];
        return;
    }

    [self report:[NSString stringWithFormat:@"Generated and ad hoc signed on device. Loading for %u.", static_cast<unsigned>(challenge)]];
    void* handle = dlopen(file.fileSystemRepresentation, RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr) {
        [self report:[NSString stringWithFormat:@"Generated and ad hoc signed. Load failed. %s", dlerror()]];
    } else {
        [self report:@"Loaded. Looking up rx_probe."];
        auto entry = reinterpret_cast<std::uint32_t (*)()>(dlsym(handle, "rx_probe"));
        if (entry == nullptr) {
            [self report:[NSString stringWithFormat:@"Lookup failed. %s", dlerror()]];
        } else {
            [self report:[NSString stringWithFormat:@"Loaded. Calling rx_probe for %u.", static_cast<unsigned>(challenge)]];
            const auto result = entry();
            [self report:[NSString stringWithFormat:@"%@ on device. Expected %u, returned %u.",
                result == challenge ? @"Passed" : @"Mismatch", static_cast<unsigned>(challenge), static_cast<unsigned>(result)]];
        }
        dlclose(handle);
    }
    [NSFileManager.defaultManager removeItemAtURL:file error:nullptr];
}

- (BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)options {
    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    UIViewController* controller = [[UIViewController alloc] init];
    controller.view.backgroundColor = UIColor.systemBackgroundColor;
    self.status = [[UILabel alloc] init];
    self.status.numberOfLines = 0;
    self.status.lineBreakMode = NSLineBreakByCharWrapping;
    NSURL* documents = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    self.record = [documents URLByAppendingPathComponent:@"last-stage.txt"];
    NSString* previous = [NSString stringWithContentsOfURL:self.record encoding:NSUTF8StringEncoding error:nullptr];
    self.status.text = previous ? [@"Previous run\n" stringByAppendingString:previous] : @"Ready to generate an ARM64 library on this device.";
    UIButton* run = [UIButton buttonWithType:UIButtonTypeSystem];
    [run setTitle:@"Run on-device probe" forState:UIControlStateNormal];
    [run addTarget:self action:@selector(runProbe) forControlEvents:UIControlEventTouchUpInside];
    UIStackView* stack = [[UIStackView alloc] initWithArrangedSubviews:@[self.status, run]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 20;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [controller.view addSubview:stack];
    UILayoutGuide* safe = controller.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:20],
        [stack.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-20],
        [stack.centerYAnchor constraintEqualToAnchor:safe.centerYAnchor]
    ]];
    self.window.rootViewController = controller;
    [self.window makeKeyAndVisible];
    return YES;
}

@end

int main(int argc, char** argv) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(ProbeDelegate.class));
    }
}
