/* The bright0nTV app on the iOS 6 Home Screen: opening it switches back to the Apple TV software. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef const void *CFTypeRef;
typedef const struct __CFAllocator *CFAllocatorRef;
typedef const struct __CFString *CFStringRef;
extern const CFAllocatorRef kCFAllocatorDefault;
extern CFStringRef CFStringCreateWithCString(CFAllocatorRef alloc, const char *cStr, uint32_t encoding);
#define kCFStringEncodingUTF8 0x08000100

typedef struct { float x, y; } CGPoint;
typedef struct { float width, height; } CGSize;
typedef struct { CGPoint origin; CGSize size; } CGRect;

typedef struct objc_class *Class;
typedef struct objc_object *id;
typedef struct objc_selector *SEL;
typedef id (*IMP)(id, SEL, ...);

extern Class objc_getClass(const char *name);
extern Class objc_allocateClassPair(Class superclass, const char *name, size_t extraBytes);
extern void objc_registerClassPair(Class cls);
extern bool class_addMethod(Class cls, SEL name, IMP imp, const char *types);
extern SEL sel_registerName(const char *str);
extern id objc_msgSend(id self, SEL op, ...);
extern void objc_msgSend_stret(void *retAddr, id self, SEL op, ...);
extern int UIApplicationMain(int argc, char *argv[], id principalClassName, id delegateClassName);

static id g_window = NULL;

static id nsstr(const char *s) {
    return (id)CFStringCreateWithCString(kCFAllocatorDefault, s, kCFStringEncodingUTF8);
}

static id new_object(const char *cls) {
    id obj = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass(cls), sel_registerName("alloc"));
    return ((id (*)(id, SEL))objc_msgSend)(obj, sel_registerName("init"));
}

static id color(const char *name) {
    return ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIColor"), sel_registerName(name));
}

/* The same logo in the same place as the switching screen that iOS4aTV.dylib shows next */
#define SWITCHING_LOGO "/private/var/ios6/switching-logo.png"
#define CONTENT_MODE_CENTER 4

static id logo_view(void) {
    id image = ((id (*)(id, SEL, id))objc_msgSend)((id)objc_getClass("UIImage"), sel_registerName("imageWithContentsOfFile:"), nsstr(SWITCHING_LOGO));
    id view = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIImageView"), sel_registerName("alloc"));
    view = ((id (*)(id, SEL, id))objc_msgSend)(view, sel_registerName("initWithImage:"), image);
    ((void (*)(id, SEL, int))objc_msgSend)(view, sel_registerName("setContentMode:"), CONTENT_MODE_CENTER);
    ((void (*)(id, SEL, id))objc_msgSend)(view, sel_registerName("setBackgroundColor:"), color("blackColor"));
    return view;
}

static void switch_to_apple_tv(void) {
    if (fork() == 0) {
        sleep(1); /* long enough to see the logo */
        execl("/usr/local/bin/ios4atv-switch", "ios4atv-switch", "tvos", (char *)NULL);
        _exit(1);
    }
}

static char app_didFinishLaunching(id self, SEL _cmd, id app, id opts) {
    (void)self;
    (void)_cmd;
    (void)app;
    (void)opts;
    id screen = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIScreen"), sel_registerName("mainScreen"));
    CGRect bounds = ((CGRect (*)(id, SEL))objc_msgSend_stret)(screen, sel_registerName("bounds"));
    g_window = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIWindow"), sel_registerName("alloc"));
    g_window = ((id (*)(id, SEL, CGRect))objc_msgSend)(g_window, sel_registerName("initWithFrame:"), bounds);

    id controller = new_object("UIViewController");
    ((void (*)(id, SEL, id))objc_msgSend)(controller, sel_registerName("setView:"), logo_view());
    ((void (*)(id, SEL, id))objc_msgSend)(g_window, sel_registerName("setRootViewController:"), controller);
    ((void (*)(id, SEL))objc_msgSend)(g_window, sel_registerName("makeKeyAndVisible"));
    switch_to_apple_tv();
    return 1;
}

int main(int argc, char *argv[]) {
    Class clsDel = objc_allocateClassPair(objc_getClass("NSObject"), "SwitchAppDelegate", 0);
    class_addMethod(clsDel, sel_registerName("application:didFinishLaunchingWithOptions:"), (IMP)app_didFinishLaunching, "c@:@@");
    objc_registerClassPair(clsDel);
    return UIApplicationMain(argc, argv, NULL, nsstr("SwitchAppDelegate"));
}
