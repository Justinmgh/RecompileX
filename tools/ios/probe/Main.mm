#import <UIKit/UIKit.h>
#import <TargetConditionals.h>
#include "Probe.hpp"
#include <dlfcn.h>
#include <cstdlib>
#include <exception>

#if TARGET_OS_SIMULATOR || !defined(__arm64__)
#error RxProbe requires a physical ARM64 iOS device
#endif

static NSString* appendRecord(NSString* stage) {
    NSURL* documents = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL* record = [documents URLByAppendingPathComponent:@"last-stage.txt"];
    NSString* previous = [NSString stringWithContentsOfURL:record encoding:NSUTF8StringEncoding error:nullptr] ?: @"";
    NSString* line = [stage stringByReplacingOccurrencesOfString:NSHomeDirectory() withString:@"<home>"];
    NSString* text = [previous stringByAppendingFormat:@"%@\n", line];
    if (text.length > 65536) {
        NSRange newline = [text rangeOfString:@"\n" options:0 range:NSMakeRange(16384, text.length - 16384)];
        text = [text substringFromIndex:NSMaxRange(newline)];
    }
    NSError* error = nil;
    if (![text writeToURL:record atomically:YES encoding:NSUTF8StringEncoding error:&error]) {
        text = [text stringByAppendingFormat:@"Record write failed (%ld)\n", (long)error.code];
    }
    NSLog(@"RxProbe %@", line);
    return text;
}

@interface RxProbeController : UIViewController
@property(nonatomic, strong) UITextView* status;
@end

@implementation RxProbeController

- (void)report:(NSString*)stage {
    self.status.text = appendRecord(stage);
    [self.status scrollRangeToVisible:NSMakeRange(self.status.text.length, 0)];
}

- (void)loadProbe:(NSURL*)file expected:(unsigned)expected generated:(BOOL)generated {
    NSData* data = [NSData dataWithContentsOfURL:file];
    if (!data) {
        [self report:@"Library file missing or unreadable"];
        return;
    }
    try {
        const std::span<const std::uint8_t> image(static_cast<const std::uint8_t*>(data.bytes), data.length);
        const auto summary = SignatureSummary(image, generated);
        [self report:[NSString stringWithUTF8String:summary.c_str()]];
        if (generated) {
            const auto result = InterpretProbe(image);
            [self report:[NSString stringWithFormat:@"Interpreted MOVZ + RET → %u (data only)", result]];
            if (result != expected) {
                [self report:@"Interpreter mismatch"];
                return;
            }
        }
    } catch (const std::exception& error) {
        [self report:[NSString stringWithFormat:@"Signature inspection failed — %s", error.what()]];
        if (generated) return;
    }

    [self report:@"Native dlopen"];
    void* handle = dlopen(file.fileSystemRepresentation, RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        const char* reason = dlerror();
        [self report:[NSString stringWithFormat:@"dlopen failed — %s", reason ? reason : "unknown"]];
        return;
    }
    const char* name = generated ? "rx_probe" : "rx_probe_reference";
    [self report:[NSString stringWithFormat:@"Loaded. Looking up %s", name]];
    auto entry = reinterpret_cast<std::uint32_t (*)()>(dlsym(handle, name));
    if (!entry) {
        const char* reason = dlerror();
        [self report:[NSString stringWithFormat:@"dlsym failed — %s", reason ? reason : "unknown"]];
    } else {
        [self report:[NSString stringWithFormat:@"Calling %s, expected %u", name, expected]];
        const auto result = entry();
        [self report:[NSString stringWithFormat:@"%@ — returned %u", result == expected ? @"PASS" : @"MISMATCH", result]];
    }
    dlclose(handle);
}

- (void)runProbe:(UIButton*)sender {
    if (sender.tag == 1) {
        [self report:[NSString stringWithFormat:@"\n%@ · Bundled reference", NSDate.date]];
        NSURL* library = [NSBundle.mainBundle.privateFrameworksURL URLByAppendingPathComponent:@"RxReference.framework/RxReference"];
        [self loadProbe:library expected:42 generated:NO];
        return;
    }
    const auto challenge = static_cast<std::uint16_t>(1 + arc4random_uniform(65535));
    [self report:[NSString stringWithFormat:@"\n%@ · On-device generation, expected %u", NSDate.date, unsigned(challenge)]];
    NSURL* file = [[NSURL fileURLWithPath:NSTemporaryDirectory() isDirectory:YES]
        URLByAppendingPathComponent:[NSUUID.UUID.UUIDString stringByAppendingString:@".dylib"]];
    try {
        const auto image = BuildProbe(challenge);
        NSData* bytes = [NSData dataWithBytes:image.data() length:image.size()];
        NSError* error = nil;
        if (![bytes writeToURL:file options:NSDataWritingAtomic error:&error]) {
            [self report:[@"Write failed. " stringByAppendingString:error.localizedDescription]];
            return;
        }
        [self report:@"Generated and wrote ad hoc image"];
    } catch (const std::exception& error) {
        [self report:[NSString stringWithFormat:@"Generation failed. %s", error.what()]];
        return;
    }
    [self loadProbe:file expected:challenge generated:YES];
    [NSFileManager.defaultManager removeItemAtURL:file error:nullptr];
}

- (void)copyReport {
    UIPasteboard.generalPasteboard.string = self.status.text;
}

- (void)exportReport:(UIButton*)sender {
    UIActivityViewController* sheet = [[UIActivityViewController alloc]
        initWithActivityItems:@[self.status.text] applicationActivities:nil];
    sheet.popoverPresentationController.sourceView = sender;
    sheet.popoverPresentationController.sourceRect = sender.bounds;
    [self presentViewController:sheet animated:YES completion:nil];
}

- (UIButton*)button:(NSString*)title action:(SEL)action {
    UIButton* button = [UIButton buttonWithType:UIButtonTypeSystem];
    [button setTitle:title forState:UIControlStateNormal];
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    [button.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    return button;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.systemBackgroundColor;
    self.status = [[UITextView alloc] init];
    self.status.font = [UIFont preferredFontForTextStyle:UIFontTextStyleBody];
    self.status.adjustsFontForContentSizeCategory = YES;
    self.status.editable = NO;
    self.status.selectable = YES;
    self.status.scrollEnabled = YES;
    UIButton* reference = [self button:@"1. Bundled" action:@selector(runProbe:)];
    reference.tag = 1;
    UIStackView* tests = [[UIStackView alloc] initWithArrangedSubviews:@[
        reference, [self button:@"2. Generate" action:@selector(runProbe:)]]];
    UIStackView* sharing = [[UIStackView alloc] initWithArrangedSubviews:@[
        [self button:@"Copy" action:@selector(copyReport)], [self button:@"Export" action:@selector(exportReport:)]]];
    tests.distribution = UIStackViewDistributionFillEqually;
    sharing.distribution = UIStackViewDistributionFillEqually;
    UIStackView* stack = [[UIStackView alloc] initWithArrangedSubviews:@[tests, self.status, sharing]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stack];
    UILayoutGuide* safe = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:12],
        [stack.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-12],
        [stack.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [stack.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor]
    ]];
}

- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [self report:[NSString stringWithFormat:@"%@ · RxProbe · iOS %@ · %@ window", NSDate.date,
        UIDevice.currentDevice.systemVersion, self.view.window.windowScene ? @"scene" : @"legacy"]];
}

@end

@interface RxProbeSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow* window;
@end

@implementation RxProbeSceneDelegate

- (void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options {
    appendRecord(@"Scene connected");
    if (![scene isKindOfClass:UIWindowScene.class]) return;
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene*)scene];
    self.window.rootViewController = [[RxProbeController alloc] init];
    [self.window makeKeyAndVisible];
}

@end

@interface RxProbeDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow* window;
@end

@implementation RxProbeDelegate

- (BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)options {
    appendRecord([NSString stringWithFormat:@"\n%@ · Application launched", NSDate.date]);
    if (![NSBundle.mainBundle objectForInfoDictionaryKey:@"UIApplicationSceneManifest"]) {
        self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
        self.window.rootViewController = [[RxProbeController alloc] init];
        [self.window makeKeyAndVisible];
    }
    return YES;
}

- (UISceneConfiguration*)application:(UIApplication*)application
    configurationForConnectingSceneSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options {
    UISceneConfiguration* config = [[UISceneConfiguration alloc] initWithName:nil sessionRole:session.role];
    config.delegateClass = RxProbeSceneDelegate.class;
    config.sceneClass = UIWindowScene.class;
    return config;
}

@end

int main(int argc, char** argv) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(RxProbeDelegate.class));
    }
}
