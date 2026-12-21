// macOS requires an application-level icon for an unbundled executable.
// Keep the Cocoa-specific code out of the portable Qt/C++ desktop.
#import <AppKit/AppKit.h>
#include <cstddef>

namespace catai::desktop {
void setMacDockIcon(const char* bytes, std::size_t length) {
    @autoreleasepool {
        NSData* data = [NSData dataWithBytes:bytes length:length];
        NSImage* icon = [[NSImage alloc] initWithData:data];
        if (icon) {
            [[NSApplication sharedApplication] setApplicationIconImage:icon];
#if !__has_feature(objc_arc)
            [icon release];
#endif
        }
    }
}
} // namespace catai::desktop
