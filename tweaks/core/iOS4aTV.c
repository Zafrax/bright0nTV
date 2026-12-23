#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

/* CoreFoundation declarations */
typedef const void *CFTypeRef;
typedef const struct __CFAllocator *CFAllocatorRef;
typedef const struct __CFString *CFStringRef;
typedef const struct __CFBoolean *CFBooleanRef;
typedef const struct __CFNumber *CFNumberRef;
typedef const struct __CFArray *CFArrayRef;
typedef const struct __CFDictionary *CFDictionaryRef;
typedef long CFIndex;

typedef struct { const void *version; void *retain; void *release; void *copyDesc; void *equal; } CFArrayCallBacks;
extern const CFAllocatorRef kCFAllocatorDefault;
extern const CFBooleanRef kCFBooleanTrue;
extern const CFBooleanRef kCFBooleanFalse;
extern const CFArrayCallBacks kCFTypeArrayCallBacks;

extern CFStringRef CFStringCreateWithCString(CFAllocatorRef alloc, const char *cStr, uint32_t encoding);
extern bool CFStringGetCString(CFStringRef theString, char *buffer, CFIndex bufferSize, uint32_t encoding);
extern CFNumberRef CFNumberCreate(CFAllocatorRef allocator, CFIndex theType, const void *valuePtr);
extern CFArrayRef CFArrayCreate(CFAllocatorRef allocator, const void **values, CFIndex numValues, const CFArrayCallBacks *callBacks);
extern const void *CFDictionaryGetValue(CFDictionaryRef theDict, const void *key);
extern unsigned long CFGetTypeID(CFTypeRef cf);
extern unsigned long CFBooleanGetTypeID(void);
extern unsigned long CFStringGetTypeID(void);
extern CFTypeRef CFPreferencesCopyAppValue(CFStringRef key, CFStringRef applicationID);
extern bool CFPreferencesAppSynchronize(CFStringRef applicationID);
extern unsigned long CFNumberGetTypeID(void);
extern bool CFNumberGetValue(CFNumberRef number, CFIndex theType, void *valuePtr);
extern bool CFBooleanGetValue(CFBooleanRef boolean);
typedef const struct __CFData *CFDataRef;
typedef struct __CFMessagePort *CFMessagePortRef;
extern CFDataRef CFDataCreate(CFAllocatorRef allocator, const uint8_t *bytes, CFIndex length);
extern CFMessagePortRef CFMessagePortCreateRemote(CFAllocatorRef allocator, CFStringRef name);
extern int32_t CFMessagePortSendRequest(CFMessagePortRef remote, int32_t msgid, CFDataRef data, double sendTimeout,
                                        double rcvTimeout, CFStringRef replyMode, CFDataRef *returnData);
extern void CFMessagePortInvalidate(CFMessagePortRef port);
typedef CFDataRef (*CFMessagePortCallBack)(CFMessagePortRef local, int32_t msgid, CFDataRef data, void *info);
typedef struct __CFRunLoop *CFRunLoopRef;
typedef struct __CFRunLoopSource *CFRunLoopSourceRef;
extern const CFStringRef kCFRunLoopCommonModes;
extern CFMessagePortRef CFMessagePortCreateLocal(CFAllocatorRef allocator, CFStringRef name, CFMessagePortCallBack callout,
                                                 void *context, uint8_t *shouldFreeInfo);
extern CFRunLoopSourceRef CFMessagePortCreateRunLoopSource(CFAllocatorRef allocator, CFMessagePortRef local, CFIndex order);
extern CFRunLoopRef CFRunLoopGetMain(void);
extern void CFRunLoopAddSource(CFRunLoopRef rl, CFRunLoopSourceRef source, CFStringRef mode);
typedef struct __CFRunLoopTimer *CFRunLoopTimerRef;
typedef void (*CFRunLoopTimerCallBack)(CFRunLoopTimerRef timer, void *info);
extern CFRunLoopTimerRef CFRunLoopTimerCreate(CFAllocatorRef allocator, double fireDate, double interval, uint32_t flags,
                                              CFIndex order, CFRunLoopTimerCallBack callout, void *context);
extern void CFRunLoopAddTimer(CFRunLoopRef rl, CFRunLoopTimerRef timer, CFStringRef mode);
extern void CFRunLoopTimerInvalidate(CFRunLoopTimerRef timer);
extern double CFAbsoluteTimeGetCurrent(void);
extern const uint8_t *CFDataGetBytePtr(CFDataRef data);
extern CFIndex CFDataGetLength(CFDataRef data);
extern CFTypeRef CFRetain(CFTypeRef cf);
extern void CFRelease(CFTypeRef cf);

#define kCFStringEncodingUTF8 0x08000100
#define kCFNumberSInt32Type 3

/* CoreGraphics types */
typedef struct { float x; float y; } CGPoint;
typedef struct { float width; float height; } CGSize;
typedef struct { CGPoint origin; CGSize size; } CGRect;
typedef struct { float a, b, c, d, tx, ty; } CGAffineTransform;
extern CGAffineTransform CGAffineTransformMakeScale(float sx, float sy);

/* Objective-C runtime */
typedef struct objc_class *Class;
typedef struct objc_object *id;
typedef struct objc_selector *SEL;
typedef id (*IMP)(id, SEL, ...);

extern Class objc_getClass(const char *name);
extern SEL sel_registerName(const char *str);
extern id objc_msgSend(id self, SEL op, ...);
typedef struct objc_method *Method;
extern Method *class_copyMethodList(Class cls, unsigned int *outCount);
extern Method class_getInstanceMethod(Class cls, SEL name);
extern Method class_getClassMethod(Class cls, SEL name);
extern SEL method_getName(Method m);
extern const char *method_getTypeEncoding(Method m);
extern const char *sel_getName(SEL sel);
extern const char *class_getName(Class cls);
extern Class object_getClass(id obj);
extern IMP method_getImplementation(Method method);
extern void *object_getInstanceVariable(id obj, const char *name, void **outValue);
extern bool class_addMethod(Class cls, SEL name, IMP imp, const char *types);
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *pool);
extern void objc_msgSend_stret(void *retAddr, id self, SEL op, ...);

/* System & Substrate */
extern const char *getprogname(void);
extern void syslog(int priority, const char *message, ...);
extern void *dlopen(const char *path, int mode);
extern void *dlsym(void *handle, const char *symbol);
typedef struct {
    const char *dli_fname;
    void *dli_fbase;
    const char *dli_sname;
    void *dli_saddr;
} Dl_info;
extern int dladdr(const void *address, Dl_info *info);
extern void MSHookFunction(void *symbol, void *replace, void **result);
extern void MSHookMessageEx(Class _class, SEL message, IMP hook, IMP *old);

/* MobileGestalt & SystemConfiguration */
extern CFTypeRef MGCopyAnswer(CFStringRef prop);
typedef uint8_t Boolean;
typedef const struct __SCNetworkReachability *SCNetworkReachabilityRef;
typedef uint32_t SCNetworkReachabilityFlags;
extern Boolean SCNetworkReachabilityGetFlags(SCNetworkReachabilityRef target, SCNetworkReachabilityFlags *flags);

static void ios4atv_log(const char *msg) {
    syslog(5, "iOS4aTV: %s", msg);
    FILE *f = fopen("/var/mobile/Library/Preferences/ios4atv_debug.log", "a");
    if (f) {
        fprintf(f, "[%s] %s\n", getprogname() ? getprogname() : "?", msg);
        fclose(f);
    }
}

static void (*orig_objc_exception_throw)(id) = NULL;
static void hook_objc_exception_throw(id exc) {
    if (exc) {
        id desc = ((id (*)(id, SEL))objc_msgSend)(exc, sel_registerName("description"));
        char buf[512] = {0};
        if (desc && CFStringGetCString((CFStringRef)desc, buf, sizeof(buf), kCFStringEncodingUTF8)) {
            ios4atv_log(buf);
        } else {
            ios4atv_log("objc_exception_throw (non-string desc)");
        }
    }
    orig_objc_exception_throw(exc);
}

/* =========================================================================
 * 1. Scoped MobileGestalt Spoofing (UI + installd ONLY; never lockdownd/audio)
 * ========================================================================= */

static int (*orig_sysctlbyname)(const char *, void *, size_t *, const void *, size_t) = NULL;

static int hook_sysctlbyname(const char *name, void *oldp, size_t *oldlenp, const void *newp, size_t newlen) {
    if (name && strcmp(name, "hw.machine") == 0) {
        const char *spoof = "iPad2,1";
        size_t len = strlen(spoof) + 1;
        if (oldp && oldlenp) {
            if (*oldlenp < len) {
                memcpy(oldp, spoof, *oldlenp);
                *oldlenp = len;
                return -1;
            }
            memcpy(oldp, spoof, len);
            *oldlenp = len;
            return 0;
        } else if (oldlenp) {
            *oldlenp = len;
            return 0;
        }
    }
    return orig_sysctlbyname(name, oldp, oldlenp, newp, newlen);
}

static CFStringRef make_cfstr(const char *s) {
    return CFStringCreateWithCString(kCFAllocatorDefault, s, kCFStringEncodingUTF8);
}

static CFTypeRef (*orig_lockdown_copy_value)(void *, CFStringRef, CFStringRef) = NULL;

static CFTypeRef hook_lockdown_copy_value(void *conn, CFStringRef domain, CFStringRef key) {
    if (!domain && key) {
        char kbuf[128] = {0};
        if (CFStringGetCString(key, kbuf, sizeof(kbuf), kCFStringEncodingUTF8)) {
            if (strcmp(kbuf, "ActivationState") == 0) {
                return make_cfstr("Activated");
            }
            if (strcmp(kbuf, "ActivationStateAcknowledged") == 0) {
                return CFRetain(kCFBooleanTrue);
            }
            if (strcmp(kbuf, "BrickState") == 0) {
                return CFRetain(kCFBooleanFalse);
            }
        }
    }
    return orig_lockdown_copy_value ? orig_lockdown_copy_value(conn, domain, key) : NULL;
}

static CFTypeRef (*orig_MGCopyAnswer_internal)(CFStringRef, const void *) = NULL;

static int gestalt_override_bool(const char *k) {
    /* Force TRUE for iPad OS & sideloading capabilities */
    if (strcmp(k, "ipad") == 0 ||
        strcmp(k, "Wildcat") == 0 ||
        strcmp(k, "applicationInstallation") == 0 ||
        strcmp(k, "homescreen-wallpaper") == 0 ||
        strcmp(k, "multitasking") == 0 ||
        strcmp(k, "hardware-keyboard") == 0 ||
        strcmp(k, "bluetooth") == 0 ||
        strcmp(k, "wifi") == 0 ||
        strcmp(k, "armv7") == 0 ||
        strcmp(k, "opengles-1") == 0 ||
        strcmp(k, "opengles-2") == 0 ||
        strcmp(k, "accessibility") == 0 ||
        strcmp(k, "gamekit") == 0 ||
        strcmp(k, "720p") == 0 ||
        strcmp(k, "io-surface-backed-images") == 0 ||
        strcmp(k, "full-6") == 0 ||
        strcmp(k, "international-settings") == 0 ||
        strcmp(k, "stand-alone-contacts") == 0 ||
        strcmp(k, "UnifiedIPod") == 0) {
        return 1;
    }
    /* Force FALSE for Apple TV flag & nonexistent sensors/cameras/cellular so Setup.app & apps never hang */
    if (strcmp(k, "appletv") == 0 ||
        strcmp(k, "any-telephony") == 0 ||
        strcmp(k, "cellular-data") == 0 ||
        strcmp(k, "BasebandChipId") == 0 ||
        strcmp(k, "still-camera") == 0 ||
        strcmp(k, "front-facing-camera") == 0 ||
        strcmp(k, "video-camera") == 0 ||
        strcmp(k, "RearFacingCameraCapability") == 0 ||
        strcmp(k, "FrontFacingCameraCapability") == 0 ||
        strcmp(k, "accelerometer") == 0 ||
        strcmp(k, "gyroscope") == 0 ||
        strcmp(k, "magnetometer") == 0 ||
        strcmp(k, "gps") == 0 ||
        strcmp(k, "gas-gauge-battery") == 0 ||
        strcmp(k, "hall-effect-sensor") == 0 ||
        strcmp(k, "ringer-switch") == 0 ||
        strcmp(k, "Retina") == 0 ||
        strcmp(k, "hidpi") == 0) {
        return 0;
    }
    return -1;
}

/* Set once per process when SpringBoard has put the HDMI output into a real 1024x768 mode (section 6) */
static bool g_hdmi1024Active = false;

/* The Apple TV reports its panel as 1280x720. Give the iPad size instead, the way iOS sees it: 768x1024 when the
   screen is turned (see apply_display_rotation). */
static int g_landscapeOrientation;
static int32_t panel_dimension_for_hdmi1024(int32_t dim, bool landscape) {
    if (dim == 1280) return landscape ? 768 : 1024;
    if (dim == 720) return landscape ? 1024 : 768;
    return dim;
}

/* Only pass the second argument on, and never write through it. Callers that give one argument leave whatever was in
   that register, so a write could land anywhere in the app. */
static CFTypeRef hook_MGCopyAnswer_internal(CFStringRef prop, const void *second) {
    if (prop) {
        char key[128];
        if (CFStringGetCString(prop, key, sizeof(key), kCFStringEncodingUTF8)) {
            if (strcmp(key, "DeviceClass") == 0 || strcmp(key, "DeviceName") == 0) {
                return make_cfstr("iPad");
            }
            if (strcmp(key, "DeviceClassNumber") == 0) {
                int32_t dc = 3; /* iPad -> loads CGFontCache.plist (_H_*) instead of CGFontCacheUT.plist (_UH_*)! */
                return CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &dc);
            }
            if (strcmp(key, "ProductType") == 0) {
                return make_cfstr("iPad2,1");
            }
            if (strcmp(key, "HWModelStr") == 0) {
                return make_cfstr("K93AP");
            }
            if (strcmp(key, "SupportedDeviceFamilies") == 0) {
                /* Support BOTH iPhone (1) and iPad (2) IPAs via Legacy iOS Kit / installd! */
                int32_t v1 = 1, v2 = 2;
                CFNumberRef n1 = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &v1);
                CFNumberRef n2 = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &v2);
                const void *vals[2] = { n1, n2 };
                CFArrayRef arr = CFArrayCreate(kCFAllocatorDefault, vals, 2, &kCFTypeArrayCallBacks);
                CFRelease(n1);
                CFRelease(n2);
                return arr;
            }
            if (strcmp(key, "main-screen-scale") == 0) {
                int32_t s = 1;
                return CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &s);
            }
            if (strcmp(key, "main-screen-pitch") == 0) {
                int32_t p = 132;
                return CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &p);
            }
            if (strcmp(key, "main-screen-class") == 0) {
                int32_t sc = 3;
                return CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &sc);
            }
            if (g_hdmi1024Active && orig_MGCopyAnswer_internal &&
                (strcmp(key, "main-screen-width") == 0 || strcmp(key, "main-screen-height") == 0)) {
                CFTypeRef real = orig_MGCopyAnswer_internal(prop, second);
                int32_t dim = 0;
                if (!real || CFGetTypeID(real) != CFNumberGetTypeID() ||
                    !CFNumberGetValue((CFNumberRef)real, kCFNumberSInt32Type, &dim)) {
                    return real;
                }
                CFRelease(real);
                dim = panel_dimension_for_hdmi1024(dim, g_landscapeOrientation != 0);
                return CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &dim);
            }
            int b = gestalt_override_bool(key);
            if (b == 1) return CFRetain(kCFBooleanTrue);
            if (b == 0) return CFRetain(kCFBooleanFalse);
        }
    }
    return orig_MGCopyAnswer_internal ? orig_MGCopyAnswer_internal(prop, second) : NULL;
}

/* =========================================================================
 * 2. backboardd HDMI Never-Blank & Display Orientation Setup
 * ========================================================================= */

static IMP orig_CAWSD_setBlanked = NULL;
static void hook_CAWSD_setBlanked(id self, SEL _cmd, char blanked) {
    /* Never blank the HDMI output on Apple TV when running iOS 6 */
    ((void (*)(id, SEL, char))orig_CAWSD_setBlanked)(self, _cmd, 0);
}

static IMP orig_CAWSD_bounds = NULL;
static bool g_appliedDisplayOrientation = false;

static CGRect hook_CAWSD_bounds(id self, SEL _cmd) {
    if (!g_appliedDisplayOrientation) {
        g_appliedDisplayOrientation = true;
        /* Read optional /var/mobile/Library/Preferences/com.ios4atv.orientation */
        char orientBuf[64] = {0};
        FILE *f = fopen("/var/mobile/Library/Preferences/com.ios4atv.orientation", "r");
        if (f) {
            if (fgets(orientBuf, sizeof(orientBuf), f)) {
                size_t l = strlen(orientBuf);
                while (l > 0 && (orientBuf[l - 1] == '\n' || orientBuf[l - 1] == '\r')) orientBuf[--l] = 0;
            }
            fclose(f);
        }
        if (orientBuf[0] != 0 && strcmp(orientBuf, "none") != 0 && orig_CAWSD_bounds) {
            CFStringRef oStr = make_cfstr(orientBuf);
            ((void (*)(id, SEL, id))objc_msgSend)(self, sel_registerName("setOrientation:"), (id)oStr);
            CFRelease(oStr);
        }
    }
    CGRect r = {{0, 0}, {1280, 720}};
    if (orig_CAWSD_bounds) {
        r = ((CGRect (*)(id, SEL))orig_CAWSD_bounds)(self, _cmd);
    }
    return r;
}

/* launchd job injection inside backboardd for iOS 6 apps */
typedef struct _launch_data *launch_data_t;
#define LAUNCH_DATA_DICTIONARY 1
extern launch_data_t launch_data_alloc(int type);
extern bool launch_data_dict_insert(launch_data_t dict, const launch_data_t what, const char *key);
extern launch_data_t launch_data_dict_lookup(const launch_data_t dict, const char *key);
extern int launch_data_get_type(const launch_data_t d);
extern launch_data_t launch_data_new_string(const char *val);
extern launch_data_t launch_msg(const launch_data_t d);

static launch_data_t (*orig_launch_msg)(const launch_data_t) = NULL;

static launch_data_t hook_launch_msg(const launch_data_t d) {
    if (d && launch_data_get_type(d) == LAUNCH_DATA_DICTIONARY &&
        access("/var/mobile/Library/Preferences/com.ios4atv.active", F_OK) == 0) {
        launch_data_t job = launch_data_dict_lookup(d, "SubmitJob");
        if (job && launch_data_get_type(job) == LAUNCH_DATA_DICTIONARY) {
            launch_data_t env = launch_data_dict_lookup(job, "EnvironmentVariables");
            if (!env || launch_data_get_type(env) != LAUNCH_DATA_DICTIONARY) {
                env = launch_data_alloc(LAUNCH_DATA_DICTIONARY);
                if (env) {
                    launch_data_dict_insert(job, env, "EnvironmentVariables");
                }
            }
            if (env) {
                launch_data_dict_insert(env, launch_data_new_string("private"), "DYLD_SHARED_REGION");
                launch_data_dict_insert(env, launch_data_new_string("/private/var/ios6/caches/ipad_cache"), "DYLD_SHARED_CACHE_DIR");
                launch_data_dict_insert(env, launch_data_new_string("1"), "DYLD_SHARED_CACHE_DONT_VALIDATE");
                launch_data_dict_insert(env, launch_data_new_string("/Library/Frameworks/CydiaSubstrate.framework/Libraries/SubstrateLoader.dylib"), "DYLD_INSERT_LIBRARIES");
                ios4atv_log("Injected iPad2,1 dyld cache + SubstrateLoader into SubmitJob!");
            }
        }
    }
    return orig_launch_msg ? orig_launch_msg(d) : NULL;
}

/* HID Eject key (0x0C / 0xB8) -> Home button (0x0C / 0x40) in backboardd.
   Hook IOHIDEventGetIntegerValue(+WithOptions) instead of IOHIDEventSystemSetCallback so we NEVER
   conflict with hidspringboard.dylib (MouseSupport touch injection)! */
typedef void *IOHIDEventRef;
static uint32_t (*fn_IOHIDEventGetType)(IOHIDEventRef) = NULL;
static uint64_t (*fn_IOHIDEventGetTimeStamp)(IOHIDEventRef) = NULL;
static uint64_t (*fn_IOHIDEventGetSenderID)(IOHIDEventRef) = NULL;
static CFIndex (*orig_IOHIDEventGetIntegerValue)(IOHIDEventRef, uint32_t) = NULL;
static CFIndex (*orig_IOHIDEventGetIntegerValueWithOptions)(IOHIDEventRef, uint32_t, uint32_t) = NULL;

#define HID_FIELD_PAGE  0x30000 /* kIOHIDEventFieldKeyboardUsagePage */
#define HID_FIELD_USAGE 0x30001 /* kIOHIDEventFieldKeyboardUsage */
#define HID_FIELD_DOWN  0x30002 /* kIOHIDEventFieldKeyboardDown */

/* Messages to this tweak in SpringBoard */
#define SCROLL_PORT_NAME "com.ios4atv.scroll"
enum {
    MESSAGE_FINGER_SCROLL = 0, /* from BTMouseEnabler: a finger sliding on a Magic Mouse */
    MESSAGE_REMOTE_ARROWS = 1, /* the pointer movement a held arrow asked for */
    MESSAGE_REMOTE_SELECT = 2  /* the center button went down */
};
enum { SCROLL_BEGIN = 0, SCROLL_MOVE = 1, SCROLL_END = 2 };
typedef struct {
    int32_t phase;
    float dx; /* right and down are positive, as seen on the TV */
    float dy;
} ScrollMessage;

/* The Apple Remote. AppleTVIR.plugin reports its buttons as keyboard events with usages no Bluetooth keyboard uses for
   its arrows, so the arrows can move the MouseSupport pointer, the center button can click, and Menu can be Home. */
enum { REMOTE_UP = 1, REMOTE_DOWN = 2, REMOTE_LEFT = 4, REMOTE_RIGHT = 8, REMOTE_SELECT = 16 };
#define REMOTE_ARROWS (REMOTE_UP | REMOTE_DOWN | REMOTE_LEFT | REMOTE_RIGHT)
#define REMOTE_TICK_US 16000
#define REMOTE_MAX_HOLD_TICKS 900 /* about 15 seconds, in case a release never arrives */

static pthread_mutex_t g_remoteLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_remoteChanged = PTHREAD_COND_INITIALIZER;
static int g_remoteHeld = 0;    /* buttons down now */
static int g_remotePressed = 0; /* pressed since the last tick, so a quick press is not missed */

static int remote_button(CFIndex page, CFIndex usage) {
    if (page == 0x0C) return usage == 0x41 ? REMOTE_SELECT : 0;
    if (page != 0x01) return 0;
    switch (usage) {
        case 0x8C: return REMOTE_UP;
        case 0x8D: return REMOTE_DOWN;
        case 0x8B: return REMOTE_LEFT;
        case 0x8A: return REMOTE_RIGHT;
        case 0x89: return REMOTE_SELECT; /* older remotes, whose center button is also Play/Pause */
        default:   return 0;
    }
}

static void note_remote_button(int button, bool down) {
    pthread_mutex_lock(&g_remoteLock);
    if (down && !(g_remoteHeld & button)) {
        g_remotePressed |= button;
        g_remoteHeld |= button;
    } else if (!down) {
        g_remoteHeld &= ~button;
    }
    pthread_cond_signal(&g_remoteChanged);
    pthread_mutex_unlock(&g_remoteLock);
}

/* Points to move per tick: small steps for a tap, faster the longer an arrow is held */
static float remote_speed(int ticks) {
    float speed = 2.0f + 0.25f * (float)ticks;
    return speed > 16.0f ? 16.0f : speed;
}

typedef struct {
    float x;
    float y;
    uint32_t buttons;
    uint8_t absolute;
    uint8_t pad[3];
} MouseSupportEvent;

/* Same messages BTMouseEnabler sends for a Bluetooth mouse: 1 shows the pointer, 0 moves it.
   Returns false if SpringBoard was too busy to take it. If SpringBoard is gone, so is the button state: nothing to retry. */
static bool send_to_mousesupport(float dx, float dy, uint32_t buttons) {
    static CFMessagePortRef port = NULL;
    static bool shown = false;
    if (!port) {
        CFStringRef name = CFStringCreateWithCString(kCFAllocatorDefault, "jp.ashikase.mousesupport", kCFStringEncodingUTF8);
        port = CFMessagePortCreateRemote(kCFAllocatorDefault, name);
        CFRelease(name);
        shown = false;
        if (!port) return true;
    }
    int32_t err = 0;
    if (!shown) {
        uint8_t on = 1;
        CFDataRef data = CFDataCreate(kCFAllocatorDefault, &on, 1);
        err = CFMessagePortSendRequest(port, 1, data, 0.05, 0.0, NULL, NULL);
        CFRelease(data);
        shown = err == 0;
    }
    if (err != -3 && err != -4) {
        MouseSupportEvent event = { dx, dy, buttons, 0, { 0, 0, 0 } };
        CFDataRef data = CFDataCreate(kCFAllocatorDefault, (const uint8_t *)&event, sizeof(event));
        err = CFMessagePortSendRequest(port, 0, data, 0.05, 0.0, NULL, NULL);
        CFRelease(data);
    }
    if (err == -3 || err == -4) { /* SpringBoard restarted: look the port up again next time */
        CFMessagePortInvalidate(port);
        CFRelease(port);
        port = NULL;
        return true;
    }
    return err == 0;
}

/* A remote can't hold the center button and an arrow together, so it can't drag. SpringBoard therefore scrolls when the
   pointer is pushed against an edge, and unlocks when the center button is pressed on the Lock Screen. */
static bool send_to_springboard(int32_t what, int32_t phase, float dx, float dy) {
    static CFMessagePortRef port = NULL;
    if (!port) {
        CFStringRef name = CFStringCreateWithCString(kCFAllocatorDefault, SCROLL_PORT_NAME, kCFStringEncodingUTF8);
        port = CFMessagePortCreateRemote(kCFAllocatorDefault, name);
        CFRelease(name);
        if (!port) return true;
    }
    ScrollMessage message = { phase, dx, dy };
    CFDataRef data = CFDataCreate(kCFAllocatorDefault, (const uint8_t *)&message, sizeof(message));
    int32_t err = CFMessagePortSendRequest(port, what, data, 0.05, 0.0, NULL, NULL);
    CFRelease(data);
    if (err == -3 || err == -4) {
        CFMessagePortInvalidate(port);
        CFRelease(port);
        port = NULL;
        return true;
    }
    return err == 0;
}

/* Moves the pointer from its own thread, so a busy SpringBoard never holds up backboardd's input */
static void *remote_pointer_thread(void *arg) {
    (void)arg;
    int ticks = 0;
    uint32_t sentButtons = 0;
    bool arrowsActive = false; /* SpringBoard still has to hear that the arrows were released */
    for (;;) {
        pthread_mutex_lock(&g_remoteLock);
        while (!g_remoteHeld && !g_remotePressed && !sentButtons && !arrowsActive) {
            ticks = 0;
            pthread_cond_wait(&g_remoteChanged, &g_remoteLock);
        }
        if (ticks > REMOTE_MAX_HOLD_TICKS) g_remoteHeld = 0;
        int state = g_remoteHeld | g_remotePressed;
        g_remotePressed = 0;
        pthread_mutex_unlock(&g_remoteLock);

        ticks = state ? ticks + 1 : 0;
        float speed = remote_speed(ticks);
        float dx = (state & REMOTE_RIGHT ? speed : 0.0f) - (state & REMOTE_LEFT ? speed : 0.0f);
        float dy = (state & REMOTE_DOWN ? speed : 0.0f) - (state & REMOTE_UP ? speed : 0.0f);
        uint32_t buttons = state & REMOTE_SELECT ? 1 : 0;
        if ((state & REMOTE_ARROWS) || buttons != sentButtons) {
            if (buttons && !sentButtons) send_to_springboard(MESSAGE_REMOTE_SELECT, 0, 0.0f, 0.0f);
            /* A button change that didn't get through is sent again on the next tick */
            if (send_to_mousesupport(dx, dy, buttons)) sentButtons = buttons;
        }
        if (state & REMOTE_ARROWS) {
            send_to_springboard(MESSAGE_REMOTE_ARROWS, SCROLL_MOVE, dx, dy);
            arrowsActive = true;
        } else if (arrowsActive) {
            arrowsActive = !send_to_springboard(MESSAGE_REMOTE_ARROWS, SCROLL_END, 0.0f, 0.0f);
        }
        usleep(REMOTE_TICK_US);
    }
    return NULL;
}

/* Whether this is a remote button going down again while it is already held, which would count as a second press.
   backboardd reads each event several times, so tell events apart by their time. */
typedef struct { bool held; uint64_t firstTime; } HeldButton;
static bool is_repeat(HeldButton *button, IOHIDEventRef event, bool down) {
    uint64_t time = fn_IOHIDEventGetTimeStamp ? fn_IOHIDEventGetTimeStamp(event) : 0;
    if (!down) {
        button->held = false;
        return false;
    }
    if (!button->held) {
        button->held = true;
        button->firstTime = time;
    }
    return time != button->firstTime;
}

/* Play/Pause has the same code on the remote and on a keyboard. The other remote buttons don't, so remember who sent
   those, and treat Play/Pause from the same sender as the remote's. */
static bool g_remoteSeen = false;
static uint64_t g_remoteSender = 0;
static uint64_t event_sender(IOHIDEventRef event) {
    return fn_IOHIDEventGetSenderID ? fn_IOHIDEventGetSenderID(event) : 0;
}

/* What backboardd should see for a keyboard event field whose real value is val. read() gets the event's real fields. */
static CFIndex remap_keyboard_field(CFIndex (*read)(IOHIDEventRef, uint32_t, uint32_t), IOHIDEventRef event,
                                    uint32_t field, uint32_t options, CFIndex val) {
    if ((field != HID_FIELD_PAGE && field != HID_FIELD_USAGE) || !event || !fn_IOHIDEventGetType ||
        fn_IOHIDEventGetType(event) != 3 /* kIOHIDEventTypeKeyboard */) {
        return val;
    }
    CFIndex page = field == HID_FIELD_PAGE ? val : read(event, HID_FIELD_PAGE, options);
    CFIndex usage = field == HID_FIELD_USAGE ? val : read(event, HID_FIELD_USAGE, options);
    bool eject = page == 0x0C && usage == 0xB8;
    bool escape = page == 0x07 && usage == 0x29;
    bool remoteMenu = page == 0x01 && usage == 0x86;
    int button = remote_button(page, usage);
    if (remoteMenu || button) {
        g_remoteSeen = true;
        g_remoteSender = event_sender(event);
    }
    bool remotePlay = page == 0x0C && usage == 0xCD && g_remoteSeen && event_sender(event) == g_remoteSender;
    if ((!eject && !escape && !remoteMenu && !remotePlay && !button) || access("/var/mobile/Library/Preferences/com.ios4atv.active", F_OK) != 0) {
        return val;
    }
    if (button) {
        if (field == HID_FIELD_USAGE) note_remote_button(button, read(event, HID_FIELD_DOWN, options) != 0);
        return field == HID_FIELD_PAGE ? 0x0C : 0; /* used up here: backboardd has its own actions for some of these */
    }
    static HeldButton menu, play;
    if ((remoteMenu || remotePlay) &&
        is_repeat(remoteMenu ? &menu : &play, event, read(event, HID_FIELD_DOWN, options) != 0)) {
        return field == HID_FIELD_PAGE ? 0x0C : 0;
    }
    if (field == HID_FIELD_PAGE) return 0x0C; /* Consumer */
    return eject || remotePlay ? 0x30 /* kHIDUsage_Csmr_Power (Lock button) */ : 0x40 /* kHIDUsage_Csmr_Menu (Home button) */;
}

static CFIndex read_event_field(IOHIDEventRef event, uint32_t field, uint32_t options) {
    (void)options;
    return orig_IOHIDEventGetIntegerValue(event, field);
}

static CFIndex hook_IOHIDEventGetIntegerValue(IOHIDEventRef event, uint32_t field) {
    CFIndex val = orig_IOHIDEventGetIntegerValue(event, field);
    return remap_keyboard_field(read_event_field, event, field, 0, val);
}

static CFIndex hook_IOHIDEventGetIntegerValueWithOptions(IOHIDEventRef event, uint32_t field, uint32_t options) {
    CFIndex val = orig_IOHIDEventGetIntegerValueWithOptions(event, field, options);
    return remap_keyboard_field(orig_IOHIDEventGetIntegerValueWithOptions, event, field, options, val);
}

/* One-shot: list what this version's display classes can do, to find where the finished picture could be scaled
   if the TV has no usable 1024x768 mode. Requested with "ios4atv-switch display probe". */
#define DISPLAY_PROBE_PATH "/var/mobile/Library/Preferences/com.ios4atv.display.probe"

static void log_display_class_methods(void) {
    static const char *const classes[] = { "CAWindowServer", "CAWindowServerDisplay", "CADisplay", "CADisplayMode" };
    if (unlink(DISPLAY_PROBE_PATH) != 0) return;
    for (size_t c = 0; c < sizeof(classes) / sizeof(classes[0]); c++) {
        Class cls = objc_getClass(classes[c]);
        unsigned int count = 0;
        Method *methods = cls ? class_copyMethodList(cls, &count) : NULL;
        for (unsigned int i = 0; i < count; i++) {
            char line[256];
            const char *types = method_getTypeEncoding(methods[i]);
            snprintf(line, sizeof(line), "Probe: -[%s %s] %s", classes[c], sel_getName(method_getName(methods[i])),
                     types ? types : "?");
            ios4atv_log(line);
        }
        free(methods);
    }
}

/* The first iPad has a 1024x768 panel that iOS treats as a 768x1024 screen turned a quarter turn, and iOS 6 still
   supports that: backboardd reports the turned size and an angle, apps pass both to GraphicsServices, and UIKit
   turns each window by that angle. Doing the same here gives iOS's landscape layouts, upright on the TV.
   SpringBoard asks for it by writing DISPLAY_ACTIVE_PATH and posting DISPLAY_NOTIFICATION; backboardd answers in
   DISPLAY_TURNED_PATH. */
#define DISPLAY_REQUEST_PATH  "/var/mobile/Library/Preferences/com.ios4atv.display"
#define DISPLAY_ACTIVE_PATH   "/var/mobile/Library/Preferences/com.ios4atv.display.active"
#define DISPLAY_TURNED_PATH   "/var/mobile/Library/Preferences/com.ios4atv.display.turned"
#define DISPLAY_ROTATION_PATH "/var/mobile/Library/Preferences/com.ios4atv.display.rotation"
#define DISPLAY_NOTIFICATION  "com.ios4atv.display.changed"

extern uint32_t notify_register_file_descriptor(const char *name, int *fd, int flags, int *token);
extern uint32_t notify_post(const char *name);

#define UI_ORIENTATION_PORTRAIT         1
#define UI_ORIENTATION_LANDSCAPE_RIGHT  3
#define UI_ORIENTATION_LANDSCAPE_LEFT   4

typedef struct {
    int degrees;     /* Panel angle for backboardd: 0 leaves the screen upright */
    int orientation; /* The interface orientation that looks upright at that angle */
} DisplayRotation;

/* DISPLAY_ROTATION_PATH holds "off", "90" or "270" (default) */
static DisplayRotation parse_display_rotation(const char *text) {
    if (strncmp(text, "off", 3) == 0) return (DisplayRotation){ 0, UI_ORIENTATION_PORTRAIT };
    if (strncmp(text, "90", 2) == 0) return (DisplayRotation){ 90, UI_ORIENTATION_LANDSCAPE_RIGHT };
    return (DisplayRotation){ 270, UI_ORIENTATION_LANDSCAPE_LEFT };
}

static DisplayRotation read_display_rotation(void) {
    char buf[16] = {0};
    FILE *f = fopen(DISPLAY_ROTATION_PATH, "r");
    if (f) {
        if (!fgets(buf, sizeof(buf), f)) buf[0] = 0;
        fclose(f);
    }
    return parse_display_rotation(buf);
}

/* The orientation iOS is told it is held in, or 0 while the screen is not turned */
static int g_landscapeOrientation = 0;

static uint32_t float_bits(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof(u));
    return u;
}

static bool is_int_dimension(uint32_t raw) {
    return raw < 0x10000;
}

static float dimension_value(uint32_t raw) {
    float f;
    if (is_int_dimension(raw)) return (float)raw;
    memcpy(&f, &raw, sizeof(f));
    return f;
}

static uint32_t dimension_like(uint32_t sample, float value) {
    return is_int_dimension(sample) ? (uint32_t)value : float_bits(value);
}

static void write_turned_answer(const char *text) {
    FILE *f = fopen(DISPLAY_TURNED_PATH, "w");
    if (!f) return;
    fputs(text, f);
    fclose(f);
}

/* Where backboardd (Apple TV 5.3, 10B809) keeps the main screen's geometry: unslid addresses of 32-bit words */
#define BB_SCREEN_WIDTH    0x46488
#define BB_SCREEN_HEIGHT   0x4648c
#define BB_SCREEN_DEGREES  0x464a0 /* int */
#define BB_SCREEN_SCALE    0x464ac /* float */
#define BB_SCREEN_RADIANS  0x464b0 /* float */

extern uint32_t _dyld_image_count(void);
extern const char *_dyld_get_image_name(uint32_t image_index);
extern const void *_dyld_get_image_header(uint32_t image_index);
extern intptr_t _dyld_get_image_vmaddr_slide(uint32_t image_index);

/* Whether a 32-bit Mach-O image has [start, end) inside one of its segments */
static bool image_contains(const void *header, uint32_t start, uint32_t end) {
    const uint32_t *h = (const uint32_t *)header;
    const uint8_t *cmd = (const uint8_t *)header + 28;
    if (h[0] != 0xfeedface) return false;
    for (uint32_t i = 0; i < h[4]; i++) {
        const uint32_t *lc = (const uint32_t *)cmd;
        if (lc[0] == 1 /* LC_SEGMENT */ && start >= lc[6] && end <= lc[6] + lc[7]) return true;
        cmd += lc[1];
    }
    return false;
}

static bool is_size_pair(float w, float h, float a, float b) {
    return (w == a && h == b) || (w == b && h == a);
}

/* Only trust the addresses if every word there looks like this screen's geometry */
static bool screen_geometry_is_valid(uint32_t w, uint32_t h, uint32_t degrees, uint32_t scale, CGSize output) {
    float fw = dimension_value(w), fh = dimension_value(h);
    return (is_size_pair(fw, fh, output.width, output.height) || is_size_pair(fw, fh, 1280.0f, 720.0f)) &&
           (degrees == 0 || degrees == 90 || degrees == 270) && scale == float_bits(1.0f);
}

/* The mouse's hidspringboard.dylib inside backboardd reads the screen size once, when it loads, and keeps every click
   inside it. That is before the output changes to 1024x768 and before the screen is turned, so part of the screen could
   not be clicked. Unslid addresses of floats in its armv6 code: */
#define HS_SCALE  0x4170
#define HS_WIDTH  0x4174
#define HS_HEIGHT 0x4178
#define HS_MAX_X  0x4280
#define HS_MAX_Y  0x4284

static bool image_name_ends_with(uint32_t image, const char *ending) {
    const char *name = _dyld_get_image_name(image);
    size_t length = name ? strlen(name) : 0, endingLength = strlen(ending);
    return length >= endingLength && strcmp(name + length - endingLength, ending) == 0;
}

static void set_touch_area(float width, float height) {
    for (uint32_t i = 0; i < _dyld_image_count(); i++) {
        if (!image_name_ends_with(i, "/hidspringboard.dylib")) continue;
        intptr_t slide = _dyld_get_image_vmaddr_slide(i);
        volatile float *w = (volatile float *)(slide + HS_WIDTH), *h = (volatile float *)(slide + HS_HEIGHT);
        volatile float *maxX = (volatile float *)(slide + HS_MAX_X), *maxY = (volatile float *)(slide + HS_MAX_Y);
        if (!image_contains(_dyld_get_image_header(i), HS_SCALE, HS_MAX_Y + 4) ||
            *(volatile float *)(slide + HS_SCALE) != 1.0f ||
            !(is_size_pair(*w, *h, 1280.0f, 720.0f) || is_size_pair(*w, *h, 1024.0f, 768.0f)) ||
            *maxX != *w - 1.0f || *maxY != *h - 1.0f) {
            ios4atv_log("Display: the mouse's touch area is not where expected; leaving it alone.");
            return;
        }
        char line[128];
        snprintf(line, sizeof(line), "Display: touch area had %dx%d, now %dx%d.", (int)*w, (int)*h, (int)width, (int)height);
        ios4atv_log(line);
        *w = width;
        *h = height;
        *maxX = width - 1.0f;
        *maxY = height - 1.0f;
        return;
    }
    ios4atv_log("Display: hidspringboard is not loaded, so there is no touch area to change.");
}

static bool set_backboardd_geometry(CGSize output, int degrees) {
    for (uint32_t i = 0; i < _dyld_image_count(); i++) {
        const char *name = _dyld_get_image_name(i);
        size_t len = name ? strlen(name) : 0;
        if (len < 11 || strcmp(name + len - 11, "/backboardd") != 0) continue;
        if (!image_contains(_dyld_get_image_header(i), BB_SCREEN_WIDTH, BB_SCREEN_RADIANS + 4)) return false;

        intptr_t slide = _dyld_get_image_vmaddr_slide(i);
        volatile uint32_t *w = (volatile uint32_t *)(slide + BB_SCREEN_WIDTH);
        volatile uint32_t *h = (volatile uint32_t *)(slide + BB_SCREEN_HEIGHT);
        volatile uint32_t *deg = (volatile uint32_t *)(slide + BB_SCREEN_DEGREES);
        volatile uint32_t *scale = (volatile uint32_t *)(slide + BB_SCREEN_SCALE);
        volatile uint32_t *rad = (volatile uint32_t *)(slide + BB_SCREEN_RADIANS);
        char line[160];
        snprintf(line, sizeof(line), "Display: backboardd had %dx%d, %d degrees, scale 0x%x, radians 0x%x.",
                 (int)dimension_value(*w), (int)dimension_value(*h), (int)*deg, (unsigned)*scale, (unsigned)*rad);
        ios4atv_log(line);
        if (!screen_geometry_is_valid(*w, *h, *deg, *scale, output)) return false;

        bool swap = degrees == 90 || degrees == 270;
        uint32_t sample = *w;
        float width = swap ? output.height : output.width, height = swap ? output.width : output.height;
        *w = dimension_like(sample, width);
        *h = dimension_like(sample, height);
        *deg = (uint32_t)degrees;
        *rad = float_bits((float)degrees * 3.14159265f / 180.0f);
        set_touch_area(width, height);
        return true;
    }
    return false;
}

/* backboardd only */
static void apply_display_rotation(void) {
    static bool turned = false;
    char line[128];
    int degrees = access(DISPLAY_ACTIVE_PATH, F_OK) == 0 ? read_display_rotation().degrees : 0;

    if (degrees == 0 && !turned) {
        write_turned_answer("no\n"); /* Never turned, so there is nothing to put back */
        return;
    }
    Class clsServer = objc_getClass("CAWindowServer");
    id server = clsServer ? ((id (*)(id, SEL))objc_msgSend)((id)clsServer, sel_registerName("serverIfRunning")) : NULL;
    id displays = server ? ((id (*)(id, SEL))objc_msgSend)(server, sel_registerName("displays")) : NULL;
    if (!displays || ((unsigned (*)(id, SEL))objc_msgSend)(displays, sel_registerName("count")) == 0) {
        ios4atv_log("Display: cannot turn the screen (no window server display).");
        return;
    }
    id display = ((id (*)(id, SEL, unsigned))objc_msgSend)(displays, sel_registerName("objectAtIndex:"), 0);
    CGRect b = ((CGRect (*)(id, SEL))objc_msgSend_stret)(display, sel_registerName("bounds"));
    if (!set_backboardd_geometry(b.size, degrees)) {
        ios4atv_log("Display: backboardd's screen geometry is not where expected; not turning the screen.");
        return;
    }
    turned = degrees != 0;
    write_turned_answer(turned ? "yes\n" : "no\n");
    snprintf(line, sizeof(line), "Display: output %dx%d, screen angle now %d.",
             (int)b.size.width, (int)b.size.height, degrees);
    ios4atv_log(line);
}

static void *display_rotation_thread(void *arg) {
    int fd = -1, token = 0, received;
    (void)arg;
    if (notify_register_file_descriptor(DISPLAY_NOTIFICATION, &fd, 0, &token) != 0) return NULL;
    while (read(fd, &received, sizeof(received)) == (ssize_t)sizeof(received)) {
        void *pool = objc_autoreleasePoolPush();
        apply_display_rotation();
        objc_autoreleasePoolPop(pool);
    }
    return NULL;
}

static void init_backboardd_hooks(void) {
    log_display_class_methods();
    pthread_t rotationThread;
    if (pthread_create(&rotationThread, NULL, display_rotation_thread, NULL) != 0) {
        ios4atv_log("Display: could not start the rotation listener.");
    }
    Class clsDisp = objc_getClass("CAWindowServerDisplay");
    if (clsDisp) {
        MSHookMessageEx(clsDisp, sel_registerName("setBlanked:"), (IMP)hook_CAWSD_setBlanked, &orig_CAWSD_setBlanked);
        MSHookMessageEx(clsDisp, sel_registerName("bounds"), (IMP)hook_CAWSD_bounds, &orig_CAWSD_bounds);
        ios4atv_log("Hooked CAWindowServerDisplay (never-blank HDMI + orientation control).");
    }
    MSHookFunction((void *)launch_msg, (void *)hook_launch_msg, (void **)&orig_launch_msg);
    ios4atv_log("Hooked launch_msg in backboardd for iPad2,1 dyld shared cache injection.");

    fn_IOHIDEventGetType = (uint32_t (*)(IOHIDEventRef))dlsym((void *)(intptr_t)(-2), "IOHIDEventGetType");
    fn_IOHIDEventGetTimeStamp = (uint64_t (*)(IOHIDEventRef))dlsym((void *)(intptr_t)(-2), "IOHIDEventGetTimeStamp");
    fn_IOHIDEventGetSenderID = (uint64_t (*)(IOHIDEventRef))dlsym((void *)(intptr_t)(-2), "IOHIDEventGetSenderID");
    void *getIntSym = dlsym((void *)(intptr_t)(-2), "IOHIDEventGetIntegerValue");
    void *getIntOptSym = dlsym((void *)(intptr_t)(-2), "IOHIDEventGetIntegerValueWithOptions");
    if (fn_IOHIDEventGetType && getIntSym) {
        MSHookFunction(getIntSym, (void *)hook_IOHIDEventGetIntegerValue, (void **)&orig_IOHIDEventGetIntegerValue);
    }
    if (fn_IOHIDEventGetType && getIntOptSym) {
        MSHookFunction(getIntOptSym, (void *)hook_IOHIDEventGetIntegerValueWithOptions, (void **)&orig_IOHIDEventGetIntegerValueWithOptions);
    }
    ios4atv_log("Hooked IOHIDEventGetIntegerValue in backboardd (Esc and remote Menu -> Home, Eject and remote Play -> Lock).");
    pthread_t remoteThread;
    if (pthread_create(&remoteThread, NULL, remote_pointer_thread, NULL) != 0) {
        ios4atv_log("Remote: could not start the pointer thread.");
    }
}

/* =========================================================================
 * 3. Ethernet-as-Wi-Fi Reachability Hook
 * ========================================================================= */

static Boolean (*orig_SCNetworkReachabilityGetFlags)(SCNetworkReachabilityRef, SCNetworkReachabilityFlags *) = NULL;

static Boolean hook_SCNetworkReachabilityGetFlags(SCNetworkReachabilityRef target, SCNetworkReachabilityFlags *flags) {
    Boolean ok = orig_SCNetworkReachabilityGetFlags(target, flags);
    if (ok && flags) {
        /* kSCNetworkReachabilityFlagsReachable = 0x02, IsWWAN = 0x40000 */
        if ((*flags) & 0x02) {
            *flags &= ~((SCNetworkReachabilityFlags)0x40000);
        }
    }
    return ok;
}

/* =========================================================================
 * 4. UIKit Idiom, Picture Frame Idle Screensaver, & Per-App 4:3 Mode
 * ========================================================================= */

static IMP orig_UIDevice_idiom = NULL;
static int hook_UIDevice_idiom(id self, SEL _cmd) {
    return 1; /* UIUserInterfaceIdiomPad */
}

/* SpringBoard Never-Dim HDMI Backlight & Lock Screen Picture Frame ("Slideshow") screensaver on idle */
static IMP orig_SB_setBacklightFactor = NULL;
static void hook_SB_setBacklightFactor(id self, SEL _cmd, float factor) {
    if (orig_SB_setBacklightFactor) {
        ((void (*)(id, SEL, float))orig_SB_setBacklightFactor)(self, _cmd, 1.0f);
    }
}

static IMP orig_SB_setBacklightFactorPending = NULL;
static void hook_SB_setBacklightFactorPending(id self, SEL _cmd, float factor) {
    if (orig_SB_setBacklightFactorPending) {
        ((void (*)(id, SEL, float))orig_SB_setBacklightFactorPending)(self, _cmd, 1.0f);
    }
}

static IMP orig_SB_setBacklightZero = NULL;
static void hook_SB_noop(id self, SEL _cmd) {
    (void)self;
    (void)_cmd;
}

static IMP orig_SBAwayView_setDimmed = NULL;
static void hook_SBAwayView_setDimmed(id self, SEL _cmd, char dimmed) {
    /* Never black-out the Lock Screen wallpaper / clock / Slide-to-Unlock bar on HDMI! */
    if (orig_SBAwayView_setDimmed) {
        ((void (*)(id, SEL, char))orig_SBAwayView_setDimmed)(self, _cmd, 0);
    }
}

/* Picture Frame as the screen saver. iOS asks for the dark screen before the Lock Screen is ready, and Picture Frame
   can't start until it is, so start it a moment later. Only when idle: a Lock button press stays on the Lock Screen. */
#define PICTURE_FRAME "PictureFramePlugin"
#define PICTURE_FRAME_DELAY 2.0
static bool g_idleLock = false;

static void perform_later(id self, const char *selector, double delay) {
    ((void (*)(id, SEL, SEL, id, double))objc_msgSend)(self, sel_registerName("performSelector:withObject:afterDelay:"),
                                                       sel_registerName(selector), NULL, delay);
}

static void cancel_picture_frame(id self) {
    ((void (*)(id, SEL, id, SEL, id))objc_msgSend)(
        (id)objc_getClass("NSObject"), sel_registerName("cancelPreviousPerformRequestsWithTarget:selector:object:"),
        self, sel_registerName("bright0nStartPictureFrame"), NULL);
}

static char ask_bool(id obj, const char *selector) {
    return obj ? ((char (*)(id, SEL))objc_msgSend)(obj, sel_registerName(selector)) : 0;
}

static id picture_frame_name(void) {
    static CFStringRef name = NULL;
    if (!name) name = make_cfstr(PICTURE_FRAME);
    return (id)name;
}

static bool picture_frame_showing(id self, id awayView) {
    if (!awayView) return false;
    id plugin = ((id (*)(id, SEL))objc_msgSend)(awayView, sel_registerName("currentAwayPluginController"));
    if (!plugin) return false;
    id name = ((id (*)(id, SEL, id))objc_msgSend)(self, sel_registerName("nameOfPluginController:"), plugin);
    return name && ((char (*)(id, SEL, id))objc_msgSend)(name, sel_registerName("isEqualToString:"), picture_frame_name());
}

static bool responds(id obj, const char *selector) {
    return obj && ((char (*)(id, SEL, SEL))objc_msgSend)(obj, sel_registerName("respondsToSelector:"),
                                                         sel_registerName(selector));
}

/* Lock Screen plugins (Picture Frame, music artwork) have their code only in the iPad's dyld cache, under the folder's
   original path. On the TV that folder is a link, so NSBundle looks for the code under the wrong path and gives up.
   Load it by its original path instead. Other plugins, such as the phone ones, must keep failing. */
#define SPRINGBOARD_PLUGINS "/System/Library/SpringBoardPlugins"
#define LOCK_PLUGIN_SUFFIX ".lockbundle"

static bool bundle_info(id bundle, const char *key, char *out, CFIndex size) {
    CFStringRef name = make_cfstr(key);
    id value = ((id (*)(id, SEL, id))objc_msgSend)(bundle, sel_registerName("objectForInfoDictionaryKey:"), (id)name);
    CFRelease(name);
    return value && CFGetTypeID((CFTypeRef)value) == CFStringGetTypeID() &&
           CFStringGetCString((CFStringRef)value, out, size, kCFStringEncodingUTF8);
}

/* Picture Frame looks for faces in each photo before showing it, unless Settings says not to, and never shows anything
   here: the face detector doesn't work on the Apple TV. Say no unless someone turned it on in Settings. */
typedef unsigned char (*GetAppBooleanValue)(CFStringRef key, CFStringRef app, unsigned char *exists);
static GetAppBooleanValue orig_GetAppBooleanValue = NULL;
static unsigned char hook_GetAppBooleanValue(CFStringRef key, CFStringRef app, unsigned char *exists) {
    unsigned char found = 0;
    unsigned char value = orig_GetAppBooleanValue(key, app, &found);
    char name[32];
    if (!found && key && CFStringGetCString(key, name, sizeof(name), kCFStringEncodingUTF8) &&
        strcmp(name, "ZoomInOnFaces") == 0) {
        found = 1;
        value = 0;
    }
    if (exists) *exists = found;
    return value;
}

static IMP orig_PictureFrame_didLoadImage = NULL;
static void hook_PictureFrame_didLoadImage(id self, SEL _cmd, id queue, id image, id asset, id source) {
    static int logged = 0;
    if (logged < 5) {
        logged++;
        char line[128];
        snprintf(line, sizeof(line), "Idle: photo from %s %s.", source ? class_getName(object_getClass(source)) : "?",
                 image ? "loaded" : "came back empty");
        ios4atv_log(line);
    }
    ((void (*)(id, SEL, id, id, id, id))orig_PictureFrame_didLoadImage)(self, _cmd, queue, image, asset, source);
}

static void init_picture_frame_hooks(void) {
    static bool done = false;
    Class cls = objc_getClass("PLPictureFramePlugin");
    if (done || !cls) return;
    done = true;
    SEL didLoad = sel_registerName("imageLoadingQueue:didLoadImage:forAsset:fromSource:");
    if (class_getInstanceMethod(cls, didLoad)) {
        MSHookMessageEx(cls, didLoad, (IMP)hook_PictureFrame_didLoadImage, &orig_PictureFrame_didLoadImage);
    }
    void *getValue = dlsym((void *)(intptr_t)(-2), "CFPreferencesGetAppBooleanValue");
    if (getValue) MSHookFunction(getValue, (void *)hook_GetAppBooleanValue, (void **)&orig_GetAppBooleanValue);
}

static Class load_lock_plugin(const char *name) {
    char path[256], executable[96], className[96];
    snprintf(path, sizeof(path), SPRINGBOARD_PLUGINS "/%s", name);
    CFStringRef bundlePath = make_cfstr(path);
    id bundle = ((id (*)(id, SEL, id))objc_msgSend)((id)objc_getClass("NSBundle"), sel_registerName("bundleWithPath:"), (id)bundlePath);
    CFRelease(bundlePath);
    if (!bundle || !bundle_info(bundle, "CFBundleExecutable", executable, sizeof(executable)) ||
        !bundle_info(bundle, "NSPrincipalClass", className, sizeof(className))) return NULL;
    snprintf(path, sizeof(path), SPRINGBOARD_PLUGINS "/%s/%s", name, executable);
    if (!dlopen(path, 1 /* RTLD_LAZY */)) return NULL;
    if (strcmp(name, PICTURE_FRAME LOCK_PLUGIN_SUFFIX) == 0) init_picture_frame_hooks();
    Class cls = objc_getClass(className);
    /* The same check as SpringBoard's own, and the class method the Lock Screen calls next */
    void *(*getProtocol)(const char *) = (void *(*)(const char *))dlsym((void *)(intptr_t)(-2), "objc_getProtocol");
    void *protocol = getProtocol ? getProtocol("SBPluginBundleController") : NULL;
    if (!cls || !protocol || !class_getClassMethod(cls, sel_registerName("rootViewController"))) return NULL;
    bool conforms = ((char (*)(id, SEL, void *))objc_msgSend)((id)cls, sel_registerName("conformsToProtocol:"), protocol);
    return conforms ? cls : NULL;
}

static IMP orig_SBPluginManager_loadPluginNamed = NULL;
static Class hook_SBPluginManager_loadPluginNamed(id self, SEL _cmd, id name) {
    Class loaded = ((Class (*)(id, SEL, id))orig_SBPluginManager_loadPluginNamed)(self, _cmd, name);
    char buf[128];
    if (loaded || !name || !CFStringGetCString((CFStringRef)name, buf, sizeof(buf), kCFStringEncodingUTF8)) return loaded;
    size_t length = strlen(buf), suffix = strlen(LOCK_PLUGIN_SUFFIX);
    if (length <= suffix || strcmp(buf + length - suffix, LOCK_PLUGIN_SUFFIX) != 0) return NULL;
    loaded = load_lock_plugin(buf);
    char msg[256];
    snprintf(msg, sizeof(msg), "Lock Screen plugin %s: %s.", buf, loaded ? class_getName(loaded) : "couldn't load it");
    ios4atv_log(msg);
    return loaded;
}

/* How far Picture Frame got: whether its code loaded, whether the Lock Screen took it, whether it is ready to be shown,
   and how many photos it found. */
static void log_picture_frame(id self, const char *when) {
    static CFStringRef bundle = NULL;
    if (!bundle) bundle = make_cfstr(PICTURE_FRAME ".lockbundle");
    id manager = (id)objc_getClass("SBPluginManager");
    if (responds(manager, "sharedInstance")) {
        manager = ((id (*)(id, SEL))objc_msgSend)(manager, sel_registerName("sharedInstance"));
    }
    id loaded = responds(manager, "loadPluginNamed:")
        ? ((id (*)(id, SEL, id))objc_msgSend)(manager, sel_registerName("loadPluginNamed:"), (id)bundle) : NULL;

    void *plugins = NULL;
    object_getInstanceVariable(self, "_awayViewPluginControllers", &plugins);
    id plugin = responds((id)plugins, "objectForKey:")
        ? ((id (*)(id, SEL, id))objc_msgSend)((id)plugins, sel_registerName("objectForKey:"), picture_frame_name()) : NULL;
    int ready = responds(plugin, "viewCanBeDisplayed") ? ask_bool(plugin, "viewCanBeDisplayed") : -1;
    int photos = -1;
    if (responds(plugin, "_assetsForPictureFrame")) {
        id assets = ((id (*)(id, SEL))objc_msgSend)(plugin, sel_registerName("_assetsForPictureFrame"));
        photos = responds(assets, "count") ? ((int (*)(id, SEL))objc_msgSend)(assets, sel_registerName("count")) : 0;
    }
    id awayView = ((id (*)(id, SEL))objc_msgSend)(self, sel_registerName("awayView"));
    char msg[256];
    snprintf(msg, sizeof(msg), "Idle: Picture Frame %s: loaded %s, plugin %s, ready %d, photos %d, showing %d.", when,
             loaded ? class_getName((Class)loaded) : "no", plugin ? class_getName(object_getClass(plugin)) : "none",
             ready, photos, picture_frame_showing(self, awayView));
    ios4atv_log(msg);
}

static void away_start_picture_frame(id self, SEL _cmd) {
    (void)_cmd;
    g_idleLock = false; /* a later alert that dims the screen isn't idling */
    if (!ask_bool(self, "isLocked")) return; /* also keeps awayView from making a new view */
    id awayView = ((id (*)(id, SEL))objc_msgSend)(self, sel_registerName("awayView"));
    bool passcode = ask_bool(awayView, "isShowingDeviceLock");
    bool available = ask_bool(self, "shouldShowSlideshowButton");
    bool showing = picture_frame_showing(self, awayView);
    char msg[128];
    snprintf(msg, sizeof(msg), "Idle: passcode pad %d, Picture Frame available %d, already showing %d.",
             passcode, available, showing);
    ios4atv_log(msg);
    if (!awayView || passcode || !available || showing) return;
    /* Not the slideshow button's own action, which turns a running Picture Frame off */
    ((void (*)(id, SEL, id))objc_msgSend)(self, sel_registerName("enableLockScreenBundleWithName:"), picture_frame_name());
    log_picture_frame(self, "asked");
    perform_later(self, "bright0nCheckPictureFrame", 3.0);
    perform_later(self, "bright0nCheckPictureFrame", 8.0);
    perform_later(self, "bright0nCheckPictureFrame", 15.0);
}

static void away_check_picture_frame(id self, SEL _cmd) {
    (void)_cmd;
    if (ask_bool(self, "isLocked")) log_picture_frame(self, "check");
}

/* Called for every lock. `automatically` is only set when the idle timer did it. */
static IMP orig_SBAway_frontLocked = NULL;
static void hook_SBAway_frontLocked(id self, SEL _cmd, char dim, int animation, char automatically, char noSound) {
    g_idleLock = automatically != 0;
    cancel_picture_frame(self);
    ((void (*)(id, SEL, char, int, char, char))orig_SBAway_frontLocked)(self, _cmd, dim, animation, automatically, noSound);
}

/* Called instead when it is already locked: by the Lock button, or when the Lock Screen has been idle. */
static IMP orig_SBAway_relock = NULL;
static void hook_SBAway_relock(id self, SEL _cmd, char buttonPress, char afterCall) {
    g_idleLock = !buttonPress && !afterCall;
    cancel_picture_frame(self);
    ((void (*)(id, SEL, char, char))orig_SBAway_relock)(self, _cmd, buttonPress, afterCall);
}

static IMP orig_SBAway_dimScreen = NULL;
static void hook_SBAway_dimScreen(id self, SEL _cmd, char animated) {
    (void)_cmd;
    (void)animated;
    /* Keep HDMI on: show the Lock Screen, then Picture Frame, instead of a dark screen. */
    bool idle = g_idleLock; /* locking here must not change why the screen is going dark */
    if (!ask_bool(self, "isLocked")) {
        ((void (*)(id, SEL))objc_msgSend)(self, sel_registerName("lock"));
    }
    g_idleLock = idle;
    cancel_picture_frame(self);
    if (idle) perform_later(self, "bright0nStartPictureFrame", PICTURE_FRAME_DELAY);
}

/* MouseSupport unlocks the Lock Screen on any mouse click, with the sound off, by calling attemptUnlock and then
   unlockWithSound:. Unless Settings > bright0nTV says a tap should unlock, ignore both, so the click reaches the slider
   like a finger would. Everything else that unlocks (Home button, SpringBoard itself) still works. */
static bool tap_unlocks(void) {
    CFStringRef domain = make_cfstr("com.ios4atv.settings");
    CFStringRef key = make_cfstr("UnlockWith");
    CFPreferencesAppSynchronize(domain); /* Settings may have changed it since the last click */
    CFTypeRef value = CFPreferencesCopyAppValue(key, domain);
    char choice[16] = {0};
    bool tap = value && CFGetTypeID(value) == CFStringGetTypeID() &&
               CFStringGetCString((CFStringRef)value, choice, sizeof(choice), kCFStringEncodingUTF8) &&
               strcmp(choice, "tap") == 0;
    if (value) CFRelease(value);
    CFRelease(key);
    CFRelease(domain);
    return tap;
}

static bool is_mousesupport_address(const void *address) {
    Dl_info info;
    return dladdr(address, &info) && info.dli_fname && strstr(info.dli_fname, "/MouseSupport.dylib");
}

/* Settings > Sounds > Lock Sounds */
static char play_lock_sound(void) {
    return ((char (*)(id, SEL))objc_msgSend)((id)objc_getClass("SBSoundPreferences"), sel_registerName("playLockSound"));
}

static IMP orig_SBAway_attemptUnlock = NULL;
static int hook_SBAway_attemptUnlock(id self, SEL _cmd) {
    /* Always silent, so a tap leaves the unlocking to the unlockWithSound: that follows */
    if (is_mousesupport_address(__builtin_return_address(0))) return 0;
    return ((int (*)(id, SEL))orig_SBAway_attemptUnlock)(self, _cmd);
}

static IMP orig_SBAway_unlockWithSound = NULL;
static int hook_SBAway_unlockWithSound(id self, SEL _cmd, char sound) {
    if (is_mousesupport_address(__builtin_return_address(0))) {
        if (!tap_unlocks()) return 0;
        sound = play_lock_sound();
    }
    return ((int (*)(id, SEL, char))orig_SBAway_unlockWithSound)(self, _cmd, sound);
}

/* Per-app 4:3 (1024x768 -> 960x720, or Portrait 768x1024 -> 540x720 for Setup.app) compatibility mode */
static bool g_checkedFourThreePref = false;
static bool g_useFourThreeForCurrentProcess = false;
static bool g_usePortraitPadForCurrentProcess = false;
static IMP orig_UIScreen_bounds = NULL;
static IMP orig_UIScreen_appFrame = NULL;
static IMP orig_UIWindow_makeKeyAndVisible = NULL;

static void ensure_four_three_pref_checked(void) {
    if (g_checkedFourThreePref) return;
    g_checkedFourThreePref = true;

    const char *prog = getprogname();
    if (!prog || strcmp(prog, "SpringBoard") == 0) return;
    if (strcmp(prog, "Setup") == 0) {
        /* iPad Setup.app is Portrait-only (768x1024); scale 0.703125x -> 540x720 centered so 100% fits on 720p! */
        g_useFourThreeForCurrentProcess = true;
        g_usePortraitPadForCurrentProcess = true;
        return;
    }

    Class clsDict = objc_getClass("NSDictionary");
    Class clsBundle = objc_getClass("NSBundle");
    Class clsStr = objc_getClass("NSString");
    if (!clsDict || !clsBundle || !clsStr) return;

    id prefPath = ((id (*)(id, SEL, const char *))objc_msgSend)((id)clsStr, sel_registerName("stringWithUTF8String:"),
                  "/var/mobile/Library/Preferences/com.ios4atv.prefs.plist");
    if (!prefPath) return;
    id prefs = ((id (*)(id, SEL, id))objc_msgSend)((id)clsDict, sel_registerName("dictionaryWithContentsOfFile:"), prefPath);
    if (!prefs) return;

    id kGlobal = ((id (*)(id, SEL, const char *))objc_msgSend)((id)clsStr, sel_registerName("stringWithUTF8String:"), "GlobalFourThree");
    id vGlobal = ((id (*)(id, SEL, id))objc_msgSend)(prefs, sel_registerName("objectForKey:"), kGlobal);
    if (vGlobal && ((char (*)(id, SEL))objc_msgSend)(vGlobal, sel_registerName("boolValue"))) {
        g_useFourThreeForCurrentProcess = true;
        ios4atv_log("Enabled global 4:3 (1024x768 -> 960x720) mode for app.");
        return;
    }

    id mainB = ((id (*)(id, SEL))objc_msgSend)((id)clsBundle, sel_registerName("mainBundle"));
    id bid = mainB ? ((id (*)(id, SEL))objc_msgSend)(mainB, sel_registerName("bundleIdentifier")) : NULL;
    if (!bid) return;

    id kApps = ((id (*)(id, SEL, const char *))objc_msgSend)((id)clsStr, sel_registerName("stringWithUTF8String:"), "FourThreeApps");
    id appsDict = ((id (*)(id, SEL, id))objc_msgSend)(prefs, sel_registerName("objectForKey:"), kApps);
    if (appsDict) {
        id vApp = ((id (*)(id, SEL, id))objc_msgSend)(appsDict, sel_registerName("objectForKey:"), bid);
        if (vApp && ((char (*)(id, SEL))objc_msgSend)(vApp, sel_registerName("boolValue"))) {
            g_useFourThreeForCurrentProcess = true;
            ios4atv_log("Enabled per-app 4:3 (1024x768 -> 960x720) mode for app.");
        }
    }
}

/* Largest scale at which a contentW x contentH iPad screen fits inside the real one with nothing cut off.
   1280x720: 0.9375 (1024x768) or 0.703125 (768x1024). Real 1024x768 output: 1.0 or 0.75. */
static float ipad_fit_scale(CGSize screen, CGSize content) {
    float sx = screen.width / content.width;
    float sy = screen.height / content.height;
    return sx < sy ? sx : sy;
}

static CGRect hook_UIScreen_bounds(id self, SEL _cmd) {
    ensure_four_three_pref_checked();
    CGRect r = {{0, 0}, {1280, 720}};
    if (orig_UIScreen_bounds) {
        r = ((CGRect (*)(id, SEL))orig_UIScreen_bounds)(self, _cmd);
    }
    if (g_useFourThreeForCurrentProcess) {
        if (g_usePortraitPadForCurrentProcess) {
            r.size.width = 768.0f;
            r.size.height = 1024.0f;
        } else if (r.size.width > r.size.height) {
            r.size.width = 1024.0f;
            r.size.height = 768.0f;
        } else {
            r.size.width = 768.0f;
            r.size.height = 1024.0f;
        }
    }
    return r;
}

static CGRect hook_UIScreen_appFrame(id self, SEL _cmd) {
    CGRect r = hook_UIScreen_bounds(self, _cmd);
    if (orig_UIScreen_appFrame) {
        CGRect origApp = ((CGRect (*)(id, SEL))orig_UIScreen_appFrame)(self, _cmd);
        CGRect real = ((CGRect (*)(id, SEL))orig_UIScreen_bounds)(self, sel_registerName("bounds"));
        bool alreadyFits = real.size.width == r.size.width && real.size.height == r.size.height;
        if (!g_useFourThreeForCurrentProcess || alreadyFits) {
            return origApp;
        }
        if (origApp.origin.y > 0.0f && r.size.height > origApp.origin.y) {
            r.origin.y = origApp.origin.y;
            r.size.height -= origApp.origin.y;
        }
    }
    return r;
}

static void hook_UIWindow_makeKeyAndVisible(id self, SEL _cmd) {
    ensure_four_three_pref_checked();
    ((void (*)(id, SEL))orig_UIWindow_makeKeyAndVisible)(self, _cmd);
    if (g_useFourThreeForCurrentProcess) {
        /* Shrink the iPad-sized window to fit the real screen, centered (0.9375x on 1280x720, 0.703125x for
           Portrait Setup). When the real screen already is 1024x768 leave the window alone:
           centering it would slide windows that start below the status bar up underneath it. */
        CGSize real = { 1280.0f, 720.0f };
        id scr = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIScreen"), sel_registerName("mainScreen"));
        if (scr && orig_UIScreen_bounds) {
            real = ((CGRect (*)(id, SEL))orig_UIScreen_bounds)(scr, sel_registerName("bounds")).size;
        }
        CGSize content = scr ? hook_UIScreen_bounds(scr, sel_registerName("bounds")).size : (CGSize){ 1024.0f, 768.0f };
        if (real.width == content.width && real.height == content.height) return;
        float s = ipad_fit_scale(real, content);
        CGAffineTransform scale = CGAffineTransformMakeScale(s, s);
        ((void (*)(id, SEL, CGAffineTransform))objc_msgSend)(self, sel_registerName("setTransform:"), scale);
        CGPoint center = { real.width * 0.5f, real.height * 0.5f };
        ((void (*)(id, SEL, CGPoint))objc_msgSend)(self, sel_registerName("setCenter:"), center);
    }
}

/* =========================================================================
 * 5. Stashed System Bundle dyld_shared_cache Path Canonicalizer
 * ========================================================================= */

static bool map_stashed_to_canonical(const char *path, char *out, size_t outSize) {
    if (!path) return false;
    const char *p = path;
    if (strncmp(p, "/private/var/ios6/root_stash/", 29) == 0) {
        p += 29;
    } else if (strncmp(p, "/var/ios6/root_stash/", 21) == 0) {
        p += 21;
    } else {
        return false;
    }

    /* ONLY rewrite PreferenceBundles (never SpringBoardPlugins like IncomingCall which hang waiting on CommCenter!) */
    if (strncmp(p, "SystemLibrary/PreferenceBundles/", 32) == 0) {
        snprintf(out, outSize, "/System/Library/PreferenceBundles/%s", p + 32);
        return true;
    }
    return false;
}

static bool (*orig_dlopen_preflight)(const char *path) = NULL;
static bool hook_dlopen_preflight(const char *path) {
    if (orig_dlopen_preflight && orig_dlopen_preflight(path)) {
        return true;
    }
    char canon[512];
    if (orig_dlopen_preflight && map_stashed_to_canonical(path, canon, sizeof(canon))) {
        return orig_dlopen_preflight(canon);
    }
    return false;
}

/* The "Re-run Setup" button on the bright0nTV page in Settings, which asks for confirmation first */
static void settings_rerun_setup(id self, SEL _cmd, id specifier) {
    (void)self;
    (void)_cmd;
    (void)specifier;
    if (fork() == 0) {
        execl("/bin/sh", "sh", "-c", "/usr/local/bin/ios4atv-switch reset-setup && sleep 1 && killall SpringBoard", (char *)NULL);
        _exit(1);
    }
}

static void init_settings_page(void) {
    Class cls = objc_getClass("PSListController");
    if (cls) class_addMethod(cls, sel_registerName("bright0nRerunSetup:"), (IMP)settings_rerun_setup, "v@:@");
}

/* With no photos on the device, Settings > Brightness & Wallpaper puts the built-in wallpaper album right on the page,
   and crashes if the photo library doesn't have that album. assetsd normally creates it. Say there are photos when it is
   missing, so the page shows its usual wallpaper row instead. */
static IMP orig_PLPhotoLibrary_hasPhoto = NULL;
static char hook_PLPhotoLibrary_hasPhoto(id self, SEL _cmd) {
    char has = ((char (*)(id, SEL))orig_PLPhotoLibrary_hasPhoto)(self, _cmd);
    Class clsAlbum = has ? NULL : objc_getClass("PLGenericAlbum");
    if (!clsAlbum) return has;
    if (((id (*)(id, SEL, id))objc_msgSend)((id)clsAlbum, sel_registerName("wallpaperAlbumInLibrary:"), self)) return has;
    ios4atv_log("Settings: the photo library has no wallpaper album.");
    return 1;
}

static void init_wallpaper_page_hook(void) {
    Class cls = objc_getClass("PLPhotoLibrary");
    if (cls && !orig_PLPhotoLibrary_hasPhoto) {
        MSHookMessageEx(cls, sel_registerName("hasAtLeastOnePhoto"), (IMP)hook_PLPhotoLibrary_hasPhoto,
                        &orig_PLPhotoLibrary_hasPhoto);
        ios4atv_log("Settings: guarding the wallpaper page.");
    }
}

static void *(*orig_dlopen)(const char *path, int mode) = NULL;
static void *hook_dlopen(const char *path, int mode) {
    void *h = orig_dlopen ? orig_dlopen(path, mode) : NULL;
    char canon[512];
    if (!h && orig_dlopen && map_stashed_to_canonical(path, canon, sizeof(canon))) {
        h = orig_dlopen(canon, mode);
    }
    if (h && path && strstr(path, "/Wallpaper.bundle/")) {
        init_wallpaper_page_hook();
    }
    return h;
}

static bool object_responds(id obj, const char *sel) {
    return obj && ((char (*)(id, SEL, SEL))objc_msgSend)(obj, sel_registerName("respondsToSelector:"),
                                                         sel_registerName(sel));
}

/* UIKit asks MobileGestalt for the device class once per process and keeps the answer. If something asks before our
   hook is in, UIKit stays an Apple TV there and skips Shared~ipad.artwork, which leaves title bars black.
   Unslid addresses in the 6.1.3 (10B329) iPad2,1 shared cache. */
#define UIKIT_BASE              0x32f68000
#define UIKIT_DEVICE_IDIOM      0x32f793d8 /* the function that keeps the answer */
#define UIKIT_DEVICE_IDIOM_ONCE 0x39a1d8a8 /* its dispatch_once token, -1 when done */
#define UIKIT_DEVICE_IDIOM_KEPT 0x39a1d8ac /* 0 iPhone, 1 iPad, 2 Apple TV */

static void correct_kept_device_idiom(const char *prog) {
    static const uint8_t code[16] = { 0x90, 0xb5, 0x44, 0xf2, 0xa8, 0x44, 0x01, 0xaf,
                                      0xc0, 0xf2, 0xaa, 0x64, 0x7c, 0x44, 0xa0, 0x69 };
    for (uint32_t i = 0; i < _dyld_image_count(); i++) {
        const char *name = _dyld_get_image_name(i);
        if (!name || !strstr(name, "/UIKit.framework/UIKit")) continue;
        const void *header = _dyld_get_image_header(i);
        if (!image_contains(header, UIKIT_DEVICE_IDIOM, UIKIT_DEVICE_IDIOM + sizeof(code)) ||
            !image_contains(header, UIKIT_DEVICE_IDIOM_ONCE, UIKIT_DEVICE_IDIOM_KEPT + 4)) return;
        uintptr_t slide = (uintptr_t)header - UIKIT_BASE;
        if (memcmp((const void *)(UIKIT_DEVICE_IDIOM + slide), code, sizeof(code)) != 0) return;
        volatile int32_t *once = (volatile int32_t *)(UIKIT_DEVICE_IDIOM_ONCE + slide);
        volatile int32_t *kept = (volatile int32_t *)(UIKIT_DEVICE_IDIOM_KEPT + slide);
        if (*once == -1 && *kept != 1) {
            char line[128];
            snprintf(line, sizeof(line), "UIKit in %s had kept device type %d; changed it to iPad.", prog, (int)*kept);
            *kept = 1;
            ios4atv_log(line);
        }
        return;
    }
}

/* The shared artwork may have been set up with the wrong answer before that. Not safe until UIKit is running. */
static void use_ipad_artwork(void) {
    static bool done = false;
    if (done) return;
    done = true;
    Class cls = objc_getClass("UIImageTableArtwork");
    if (!cls || !object_responds((id)cls, "sharedInstance")) return;
    id artwork = ((id (*)(id, SEL))objc_msgSend)((id)cls, sel_registerName("sharedInstance"));
    if (artwork && object_responds(artwork, "setPreferredIdiom:")) {
        ((void (*)(id, SEL, int))objc_msgSend)(artwork, sel_registerName("setPreferredIdiom:"), 1);
    }
}

static IMP orig_NavBg_update = NULL;
static void hook_NavBg_update(id self, SEL _cmd) {
    use_ipad_artwork();
    ((void (*)(id, SEL))orig_NavBg_update)(self, _cmd);
    id img = ((id (*)(id, SEL))objc_msgSend)(self, sel_registerName("image"));
    if (!img) {
        int style = ((int (*)(id, SEL))objc_msgSend)(self, sel_registerName("barStyle"));
        const char *imgName = "UINavigationBarSilverBackground.png";
        if (style == 1) {
            imgName = "UINavigationBarBlackOpaqueBackground.png";
        } else if (style == 2) {
            imgName = "UINavigationBarBlackTranslucentBackground.png";
        }
        Class clsImg = objc_getClass("UIImage");
        Class clsStr = objc_getClass("NSString");
        if (clsImg && clsStr) {
            id nsName = ((id (*)(id, SEL, const char *))objc_msgSend)((id)clsStr, sel_registerName("stringWithUTF8String:"), imgName);
            id fallback = ((id (*)(id, SEL, id))objc_msgSend)((id)clsImg, sel_registerName("kitImageNamed:"), nsName);
            if (fallback) {
                ((void (*)(id, SEL, id))objc_msgSend)(self, sel_registerName("setImage:"), fallback);
            }
        }
    }
}

/* =========================================================================
 * 6. Real 1024x768 HDMI Output (opt-in trial)
 *
 * Instead of resizing each app, ask the display itself for 1024x768, so everything lays out on an iPad-sized
 * screen. Only modes the Apple TV lists for the connected TV are ever requested. SpringBoard does this before
 * UIKit reads the screen size, using the same CADisplay calls AppleTV.app logs when it picks its own mode.
 *
 * DISPLAY_REQUEST_PATH holds "try" (this SpringBoard launch only) or "keep" (every launch). A trial is deleted
 * before the mode changes, so if the TV shows nothing, restarting SpringBoard goes back to 1280x720.
 * ========================================================================= */

typedef enum { DISPLAY_REQUEST_720P, DISPLAY_REQUEST_TRY, DISPLAY_REQUEST_KEEP } DisplayRequest;

static DisplayRequest read_display_request(const char *path) {
    char buf[16] = {0};
    FILE *f = fopen(path, "r");
    if (!f) return DISPLAY_REQUEST_720P;
    if (!fgets(buf, sizeof(buf), f)) buf[0] = 0;
    fclose(f);
    buf[strcspn(buf, "\r\n")] = 0;
    if (strcmp(buf, "keep") == 0) return DISPLAY_REQUEST_KEEP;
    if (strcmp(buf, "try") == 0) {
        /* A trial that cannot be cleared would come back on every launch, so refuse it. */
        return unlink(path) == 0 ? DISPLAY_REQUEST_TRY : DISPLAY_REQUEST_720P;
    }
    return DISPLAY_REQUEST_720P;
}

/* Modes describe themselves as "<CADisplayMode 1024 x 768; pixelAspect 1>" */
static bool mode_description_matches(const char *desc, int width, int height) {
    char want[48];
    snprintf(want, sizeof(want), "CADisplayMode %d x %d;", width, height);
    return desc && strstr(desc, want) != NULL;
}

static void describe_object(id obj, char *out, size_t outSize) {
    out[0] = 0;
    id desc = obj ? ((id (*)(id, SEL))objc_msgSend)(obj, sel_registerName("description")) : NULL;
    if (!desc || !CFStringGetCString((CFStringRef)desc, out, (CFIndex)outSize, kCFStringEncodingUTF8)) {
        snprintf(out, outSize, "(none)");
    }
}

static id current_display_mode(id display) {
    return ((id (*)(id, SEL))objc_msgSend)(display, sel_registerName("currentMode"));
}

static bool display_is_in_mode(id display, int width, int height) {
    char desc[128];
    describe_object(current_display_mode(display), desc, sizeof(desc));
    return mode_description_matches(desc, width, height);
}

static bool switch_display_mode(id display, int width, int height) {
    char desc[128], line[192];
    id modes = ((id (*)(id, SEL))objc_msgSend)(display, sel_registerName("availableModes"));
    unsigned count = modes ? ((unsigned (*)(id, SEL))objc_msgSend)(modes, sel_registerName("count")) : 0;
    id wanted = NULL;
    for (unsigned i = 0; i < count; i++) {
        id mode = ((id (*)(id, SEL, unsigned))objc_msgSend)(modes, sel_registerName("objectAtIndex:"), i);
        describe_object(mode, desc, sizeof(desc));
        if (!wanted && mode_description_matches(desc, width, height)) wanted = mode;
    }
    if (!wanted) {
        snprintf(line, sizeof(line), "Display: %dx%d is not offered for this TV.", width, height);
        ios4atv_log(line);
        return false;
    }
    ((void (*)(id, SEL, id))objc_msgSend)(display, sel_registerName("setCurrentMode:"), wanted);
    for (int i = 0; i < 30; i++) { /* HDMI can take a moment to settle; wait up to 3 seconds */
        if (display_is_in_mode(display, width, height)) {
            snprintf(line, sizeof(line), "Display: now in %dx%d.", width, height);
            ios4atv_log(line);
            return true;
        }
        usleep(100000);
    }
    describe_object(current_display_mode(display), desc, sizeof(desc));
    snprintf(line, sizeof(line), "Display: asked for %dx%d but got %s.", width, height, desc);
    ios4atv_log(line);
    return false;
}

static void log_display_modes(id display) {
    char desc[128], line[192];
    id modes = ((id (*)(id, SEL))objc_msgSend)(display, sel_registerName("availableModes"));
    unsigned count = modes ? ((unsigned (*)(id, SEL))objc_msgSend)(modes, sel_registerName("count")) : 0;
    for (unsigned i = 0; i < count; i++) {
        id mode = ((id (*)(id, SEL, unsigned))objc_msgSend)(modes, sel_registerName("objectAtIndex:"), i);
        describe_object(mode, desc, sizeof(desc));
        snprintf(line, sizeof(line), "Display: TV offers %s", desc);
        ios4atv_log(line);
    }
    describe_object(current_display_mode(display), desc, sizeof(desc));
    snprintf(line, sizeof(line), "Display: current mode is %s", desc);
    ios4atv_log(line);
}

/* Ask backboardd to match DISPLAY_ACTIVE_PATH, and wait up to 3 seconds for its answer.
   Returns whether the screen is turned now. */
static bool request_display_rotation(void) {
    unlink(DISPLAY_TURNED_PATH);
    notify_post(DISPLAY_NOTIFICATION);
    for (int i = 0; i < 30; i++) {
        char buf[8] = {0};
        FILE *f = fopen(DISPLAY_TURNED_PATH, "r");
        if (f) {
            if (!fgets(buf, sizeof(buf), f)) buf[0] = 0;
            fclose(f);
            if (strchr(buf, '\n')) return strncmp(buf, "yes", 3) == 0; /* A complete line, not a partial write */
        }
        usleep(100000);
    }
    return false;
}

static bool write_active_marker(const char *text) {
    FILE *f = fopen(DISPLAY_ACTIVE_PATH, "w");
    if (!f) return false;
    fputs(text, f);
    fclose(f);
    return true;
}

static bool active_marker_says_landscape(void) {
    char buf[32] = {0};
    FILE *f = fopen(DISPLAY_ACTIVE_PATH, "r");
    if (!f) return false;
    if (!fgets(buf, sizeof(buf), f)) buf[0] = 0;
    fclose(f);
    return strstr(buf, "landscape") != NULL;
}

/* SpringBoard only: choose the output mode, then leave a marker so every app launched later knows it. */
static void apply_display_request(void) {
    bool wasOurs = unlink(DISPLAY_ACTIVE_PATH) == 0;
    DisplayRequest request = read_display_request(DISPLAY_REQUEST_PATH);

    Class clsDisplay = objc_getClass("CADisplay");
    id display = clsDisplay ? ((id (*)(id, SEL))objc_msgSend)((id)clsDisplay, sel_registerName("mainDisplay")) : NULL;
    if (!object_responds(display, "availableModes") || !object_responds(display, "currentMode") ||
        !object_responds(display, "setCurrentMode:")) {
        ios4atv_log("Display: no display mode control here; leaving the output alone.");
        return;
    }
    log_display_modes(display);

    if (request != DISPLAY_REQUEST_720P) {
        if (switch_display_mode(display, 1024, 768)) {
            if (write_active_marker("1024x768\n")) {
                DisplayRotation rot = read_display_rotation();
                g_hdmi1024Active = true;
                bool turned = request_display_rotation();
                if (turned && write_active_marker("1024x768 landscape\n")) {
                    g_landscapeOrientation = rot.orientation;
                } else if (rot.degrees != 0) {
                    ios4atv_log("Display: the screen did not turn; staying in the upright layout.");
                }
                return;
            }
            ios4atv_log("Display: could not record the 1024x768 mode for apps; undoing it.");
        }
    }
    /* backboardd keeps the last mode when only SpringBoard restarts, so put 720p back after a trial.
       Never touch a mode that we did not set. */
    if ((wasOurs || request != DISPLAY_REQUEST_720P) && display_is_in_mode(display, 1024, 768)) {
        request_display_rotation();
        switch_display_mode(display, 1280, 720);
    }
}

/* UIKit treats the TV as an external display, like one plugged into an iPad: it then ignores the screen angle, and
   apps lay out as if there were no status bar, which hides their title bars behind it. The TV is the main screen. */
static IMP orig_UIScreen_isExternal = NULL;
static char hook_UIScreen_isExternal(id self, SEL _cmd) {
    if (((char (*)(id, SEL))objc_msgSend)(self, sel_registerName("_isMainScreen"))) return 0;
    return ((char (*)(id, SEL))orig_UIScreen_isExternal)(self, _cmd);
}

static void init_main_screen_hook(void) {
    Class cls = objc_getClass("UIScreen");
    if (cls && class_getInstanceMethod(cls, sel_registerName("_isExternal")) &&
        class_getInstanceMethod(cls, sel_registerName("_isMainScreen"))) {
        MSHookMessageEx(cls, sel_registerName("_isExternal"), (IMP)hook_UIScreen_isExternal, &orig_UIScreen_isExternal);
    }
}

/* There is no accelerometer, so iOS never learns that the screen is sideways. Tell it, wherever it asks. */
static int (*orig_BKHIDServicesGetNonFlatDeviceOrientation)(void) = NULL;
static int hook_BKHIDServicesGetNonFlatDeviceOrientation(void) {
    return g_landscapeOrientation;
}

static IMP orig_SB_interfaceOrientation = NULL;
static int hook_SB_interfaceOrientation(id self, SEL _cmd) {
    return g_landscapeOrientation;
}

/* SpringBoard forces upright for its first launch screen; force landscape instead */
static IMP orig_SBLock_override = NULL;
static void hook_SBLock_override(id self, SEL _cmd, id reason, int orientation) {
    ((void (*)(id, SEL, id, int))orig_SBLock_override)(self, _cmd, reason, g_landscapeOrientation);
}

static void init_landscape_hooks(bool isSpringBoard) {
    void *nonFlat = dlsym((void *)(intptr_t)(-2), "BKHIDServicesGetNonFlatDeviceOrientation");
    if (nonFlat) {
        MSHookFunction(nonFlat, (void *)hook_BKHIDServicesGetNonFlatDeviceOrientation,
                       (void **)&orig_BKHIDServicesGetNonFlatDeviceOrientation);
    } else if (isSpringBoard) {
        ios4atv_log("Display: BKHIDServicesGetNonFlatDeviceOrientation not found.");
    }
    if (!isSpringBoard) return;
    Class clsSB = objc_getClass("SpringBoard");
    if (clsSB) {
        MSHookMessageEx(clsSB, sel_registerName("interfaceOrientationForCurrentDeviceOrientation"),
                        (IMP)hook_SB_interfaceOrientation, &orig_SB_interfaceOrientation);
    }
    Class clsLock = objc_getClass("SBOrientationLockManager");
    if (clsLock) {
        MSHookMessageEx(clsLock, sel_registerName("enableLockOverrideForReason:forceOrientation:"),
                        (IMP)hook_SBLock_override, &orig_SBLock_override);
    }
}

/* What UIKit ended up with, which is what decides whether the mode alone is enough */
/* Scrolling with a Magic Mouse: BTMouseEnabler sends how far the finger slid, and this drags a finger on the screen from
   the MouseSupport pointer, through the same libhidsupport calls MouseSupport clicks with. The pointer stays put. */
/* A nonzero button is a finger down or moving, 0 lifts it. (hid_inject_button_down is not for touches: it presses the
   hardware buttons, 0 being Home.) */
static void (*fn_hid_abs_move)(uint16_t button, float x, float y) = NULL;
static bool g_scrolling = false;
static CGPoint g_scrollPoint, g_scrollStart;
#define TAP_WANDER 10.0f /* a finger that moved less than this counts as a tap */
#define SCROLL_LOST_AFTER 2.0 /* seconds without news from the mouse, in case the message that ends a scroll got lost */
#define SIDE_SWIPE_GAIN 2.0f  /* a swipe across the narrow mouse has to be enough for a whole page */
static CFRunLoopTimerRef g_scrollTimer = NULL;
static double g_lastScrollTime = 0;
static bool g_sideSwipe = false;

static float clamp_to(float value, float size) {
    return value < 0.0f ? 0.0f : (value > size - 1.0f ? size - 1.0f : value);
}

static void end_scroll(void) {
    if (!g_scrolling) return;
    g_scrolling = false;
    if (g_scrollTimer) {
        CFRunLoopTimerInvalidate(g_scrollTimer);
        CFRelease(g_scrollTimer);
        g_scrollTimer = NULL;
    }
    fn_hid_abs_move(0, g_scrollPoint.x, g_scrollPoint.y);
}

static void scroll_timer(CFRunLoopTimerRef timer, void *info) {
    (void)timer;
    (void)info;
    if (CFAbsoluteTimeGetCurrent() - g_lastScrollTime >= SCROLL_LOST_AFTER) end_scroll();
}

/* The pointer and injected touches use the upright 768x1024 screen, so turn TV directions the way the picture is turned */
static CGPoint tv_to_screen(float dx, float dy) {
    if (g_landscapeOrientation == 4) return (CGPoint){ dy, -dx };
    if (g_landscapeOrientation == 3) return (CGPoint){ -dy, dx };
    return (CGPoint){ dx, dy };
}

static CGSize screen_size(void) {
    id screen = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIScreen"), sel_registerName("mainScreen"));
    return ((CGRect (*)(id, SEL))objc_msgSend_stret)(screen, sel_registerName("bounds")).size;
}

static bool pointer_location(CGPoint *out) {
    id app = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIApplication"), sel_registerName("sharedApplication"));
    if (!object_responds(app, "mouseLocation")) return false;
    *out = ((CGPoint (*)(id, SEL))objc_msgSend_stret)(app, sel_registerName("mouseLocation"));
    return true;
}

static void begin_scroll(CGPoint from) {
    end_scroll();
    g_scrollPoint = g_scrollStart = from;
    fn_hid_abs_move(1, from.x, from.y);
    g_scrolling = true;
    g_scrollTimer = CFRunLoopTimerCreate(kCFAllocatorDefault, CFAbsoluteTimeGetCurrent() + 0.5, 0.5, 0, 0, scroll_timer, NULL);
    if (g_scrollTimer) CFRunLoopAddTimer(CFRunLoopGetMain(), g_scrollTimer, kCFRunLoopCommonModes);
}

static void move_scroll(CGPoint by) {
    CGSize size = screen_size();
    g_scrollPoint.x = clamp_to(g_scrollPoint.x + by.x, size.width);
    g_scrollPoint.y = clamp_to(g_scrollPoint.y + by.y, size.height);
    fn_hid_abs_move(1, g_scrollPoint.x, g_scrollPoint.y);
}

static void finger_scroll(const ScrollMessage *message) {
    CGPoint pointer;
    float dx = message->dx, dy = message->dy;
    if (message->phase == SCROLL_BEGIN) {
        if (!pointer_location(&pointer)) return;
        begin_scroll(pointer);
        g_sideSwipe = dx * dx > dy * dy;
    } else if (!g_scrolling) {
        return;
    }
    if (g_sideSwipe) {
        dx *= SIDE_SWIPE_GAIN;
        dy = 0.0f;
    }
    CGPoint by = tv_to_screen(dx, dy);
    CGSize size = screen_size();
    float x = g_scrollPoint.x + by.x, y = g_scrollPoint.y + by.y;
    bool pastEdge = x < 0.0f || y < 0.0f || x > size.width - 1.0f || y > size.height - 1.0f;
    move_scroll(by);
    /* Holding the finger still at the edge would lose its speed, and a page would snap back. Let go while it moves. */
    float movedX = g_scrollPoint.x - g_scrollStart.x, movedY = g_scrollPoint.y - g_scrollStart.y;
    if (pastEdge && movedX * movedX + movedY * movedY > TAP_WANDER * TAP_WANDER) end_scroll();
}

/* MouseSupport never hides its pointer, so hide it when the mouse and remote have been still for a while. Only its picture
   is hidden: turning MouseSupport off with setMousePointerEnabled: would throw the pointer away, and moving the mouse
   doesn't bring it back. The picture is only in a global, at a fixed place in the MouseSupport this was written for. */
#define POINTER_HIDE_AFTER 5.0 /* seconds */
#define MOUSESUPPORT_SET_ENABLED 0x5e10
#define MOUSESUPPORT_POINTER_VIEW 0x833c
static CFRunLoopTimerRef g_pointerTimer = NULL; /* exists while the pointer is shown */
static double g_pointerUsed = 0;
static bool g_pointerPressed = false;

static id pointer_view(void) {
    static uintptr_t base = 0;
    static bool looked = false;
    if (!looked) {
        looked = true;
        SEL setEnabled = sel_registerName("setMousePointerEnabled:");
        Method method = class_getInstanceMethod(objc_getClass("SpringBoard"), setEnabled);
        void *imp = method ? (void *)method_getImplementation(method) : NULL;
        Dl_info info;
        if (imp && is_mousesupport_address(imp) && dladdr(imp, &info) &&
            ((uintptr_t)imp & ~(uintptr_t)1) - (uintptr_t)info.dli_fbase == MOUSESUPPORT_SET_ENABLED) {
            base = (uintptr_t)info.dli_fbase;
        } else {
            ios4atv_log("Pointer: unknown MouseSupport version, so it won't hide.");
        }
    }
    id view = base ? *(id *)(base + MOUSESUPPORT_POINTER_VIEW) : NULL;
    return view && object_getClass(view) == objc_getClass("UIImageView") ? view : NULL;
}

static void set_pointer_hidden(bool hidden) {
    id view = pointer_view();
    if (view) ((void (*)(id, SEL, char))objc_msgSend)(view, sel_registerName("setHidden:"), hidden);
}

static void pointer_timer(CFRunLoopTimerRef timer, void *info) {
    (void)info;
    if (g_pointerPressed || g_scrolling || CFAbsoluteTimeGetCurrent() - g_pointerUsed < POINTER_HIDE_AFTER) return;
    set_pointer_hidden(true);
    CFRunLoopTimerInvalidate(timer);
    CFRelease(timer);
    g_pointerTimer = NULL;
}

static void pointer_used(void) {
    g_pointerUsed = CFAbsoluteTimeGetCurrent();
    if (g_pointerTimer) return;
    set_pointer_hidden(false);
    g_pointerTimer = CFRunLoopTimerCreate(kCFAllocatorDefault, g_pointerUsed + 1.0, 1.0, 0, 0, pointer_timer, NULL);
    if (g_pointerTimer) CFRunLoopAddTimer(CFRunLoopGetMain(), g_pointerTimer, kCFRunLoopCommonModes);
}

/* A click while the scroll finger is still down would only move that finger, and end up where the scroll began. */
static IMP orig_SB_handleMouse = NULL;
static void hook_SB_handleMouse(id self, SEL _cmd, CGPoint point, int buttons) {
    static int before = 0;
    static CGPoint last = { -1.0f, -1.0f };
    /* Some mice keep reporting while they lie still */
    bool used = point.x != last.x || point.y != last.y || buttons != before;
    if (buttons && !before) end_scroll();
    before = buttons;
    last = point;
    ((void (*)(id, SEL, CGPoint, int))orig_SB_handleMouse)(self, _cmd, point, buttons);
    g_pointerPressed = buttons != 0;
    if (used) pointer_used();
}

/* How far along one axis a drag should go when the pointer is pushed by d at position p: only at that edge, and the
   other way, because the content follows the finger */
static float edge_drag(float p, float d, float size) {
    bool atEdge = (d < 0.0f && p <= 2.0f) || (d > 0.0f && p >= size - 3.0f);
    return atEdge ? -d : 0.0f;
}

#define EDGE_SCROLL_START 14.0f  /* more than the 10 points iOS allows a tap to wander, so it never counts as one */
#define EDGE_SCROLL_MARGIN 60.0f /* lift the finger and start again from the middle before it runs off the screen */

static void edge_scroll(const ScrollMessage *message) {
    CGPoint pointer;
    if (!pointer_location(&pointer)) return;
    CGSize size = screen_size();
    CGPoint push = tv_to_screen(message->dx, message->dy);
    CGPoint drag = { edge_drag(pointer.x, push.x, size.width), edge_drag(pointer.y, push.y, size.height) };
    if (drag.x == 0.0f && drag.y == 0.0f) {
        end_scroll();
        return;
    }
    if (g_scrolling && ((drag.x < 0.0f && g_scrollPoint.x < EDGE_SCROLL_MARGIN) ||
                        (drag.x > 0.0f && g_scrollPoint.x > size.width - EDGE_SCROLL_MARGIN) ||
                        (drag.y < 0.0f && g_scrollPoint.y < EDGE_SCROLL_MARGIN) ||
                        (drag.y > 0.0f && g_scrollPoint.y > size.height - EDGE_SCROLL_MARGIN))) {
        end_scroll();
    }
    if (!g_scrolling) {
        CGPoint from = { drag.x != 0.0f ? size.width / 2 : pointer.x, drag.y != 0.0f ? size.height / 2 : pointer.y };
        begin_scroll(from);
        if (drag.x != 0.0f) drag.x = drag.x < 0.0f ? -EDGE_SCROLL_START : EDGE_SCROLL_START;
        if (drag.y != 0.0f) drag.y = drag.y < 0.0f ? -EDGE_SCROLL_START : EDGE_SCROLL_START;
    }
    move_scroll(drag);
}

static void remote_unlock(void) {
    id away = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("SBAwayController"), sel_registerName("sharedAwayController"));
    if (!away || !((char (*)(id, SEL))objc_msgSend)(away, sel_registerName("isLocked"))) return;
    ((void (*)(id, SEL, char))objc_msgSend)(away, sel_registerName("unlockWithSound:"), play_lock_sound());
}

static CFDataRef scroll_message(CFMessagePortRef port, int32_t msgid, CFDataRef data, void *info) {
    (void)port;
    (void)info;
    if (!data || CFDataGetLength(data) != (CFIndex)sizeof(ScrollMessage)) return NULL;
    ScrollMessage message;
    memcpy(&message, CFDataGetBytePtr(data), sizeof(message));
    g_lastScrollTime = CFAbsoluteTimeGetCurrent();
    pointer_used();
    if (msgid == MESSAGE_REMOTE_SELECT) {
        remote_unlock();
    } else if (message.phase == SCROLL_END) {
        end_scroll();
    } else if (msgid == MESSAGE_FINGER_SCROLL) {
        finger_scroll(&message);
    } else if (msgid == MESSAGE_REMOTE_ARROWS) {
        edge_scroll(&message);
    }
    return NULL;
}

static void init_scrolling(void) {
    void *lib = dlopen("/usr/local/lib/libhidsupport.dylib", 1);
    if (!lib) return;
    fn_hid_abs_move = (void (*)(uint16_t, float, float))dlsym(lib, "hid_inject_mouse_abs_move");
    if (!fn_hid_abs_move) return;
    /* MouseSupport adds this method when it loads */
    Class clsSB = objc_getClass("SpringBoard");
    SEL handleMouse = sel_registerName("handleMouseEventAtPoint:buttons:");
    if (clsSB && class_getInstanceMethod(clsSB, handleMouse)) {
        MSHookMessageEx(clsSB, handleMouse, (IMP)hook_SB_handleMouse, &orig_SB_handleMouse);
    }
    CFStringRef name = make_cfstr(SCROLL_PORT_NAME);
    CFMessagePortRef port = CFMessagePortCreateLocal(kCFAllocatorDefault, name, scroll_message, NULL, NULL);
    CFRelease(name);
    CFRunLoopSourceRef source = port ? CFMessagePortCreateRunLoopSource(kCFAllocatorDefault, port, 0) : NULL;
    if (!source) {
        ios4atv_log("Scrolling: could not open its message port.");
        return;
    }
    CFRunLoopAddSource(CFRunLoopGetMain(), source, kCFRunLoopCommonModes);
    CFRelease(source);
}

static IMP orig_SB_didFinishLaunching = NULL;
static void hook_SB_didFinishLaunching(id self, SEL _cmd, id app) {
    use_ipad_artwork();
    init_scrolling();
    ((void (*)(id, SEL, id))orig_SB_didFinishLaunching)(self, _cmd, app);
    id scr = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIScreen"), sel_registerName("mainScreen"));
    if (!scr) return;
    CGRect b = ((CGRect (*)(id, SEL))objc_msgSend_stret)(scr, sel_registerName("bounds"));
    int orientation = object_responds(self, "activeInterfaceOrientation")
        ? ((int (*)(id, SEL))objc_msgSend)(self, sel_registerName("activeInterfaceOrientation")) : 0;
    char line[160];
    snprintf(line, sizeof(line), "Display: Home Screen is %dx%d, orientation %d, 1024x768 output %s.",
             (int)b.size.width, (int)b.size.height, orientation, g_hdmi1024Active ? "on" : "off");
    ios4atv_log(line);
}

/* =========================================================================
 * Switching screen: our logo on black while backboardd restarts between Apple TV and iOS 6
 *
 * ios4atv-switch leaves a marker just before it restarts backboardd. The new backboardd removes it first, so a problem
 * here can only happen once, then draws the logo below every other window, like Apple's own boot logo. The Home Screen
 * or the Apple TV menu covers it as soon as it draws.
 * ========================================================================= */

#define SWITCHING_MARKER "/var/mobile/Library/Preferences/com.ios4atv.switching"
#define SWITCHING_LOGO   "/private/var/ios6/switching-logo.png"
#define SWITCHING_TICK 0.1
#define SWITCHING_WAIT_TICKS 100 /* 10 s for the display to come up */
#define SWITCHING_SHOW_TICKS 200 /* 20 s, longer than a switch takes */
#define SWITCHING_LEVEL -3000.0f /* the same as Apple's */

extern void *CGDataProviderCreateWithCFData(CFDataRef data);
extern void *CGImageCreateWithPNGDataProvider(void *provider, const float *decode, bool interpolate, int intent);
extern size_t CGImageGetWidth(void *image);
extern size_t CGImageGetHeight(void *image);
extern void *CGColorSpaceCreateDeviceRGB(void);
extern void *CGColorCreate(void *space, const float *components);

static id g_switchingContext = NULL, g_switchingRoot = NULL, g_switchingPicture = NULL;
static CGSize g_switchingPictureSize, g_switchingScreen;

static id send(id obj, const char *selector) {
    return ((id (*)(id, SEL))objc_msgSend)(obj, sel_registerName(selector));
}

static void transaction(const char *selector) {
    send((id)objc_getClass("CATransaction"), selector);
}

/* The size of the picture sent to the TV, or 0x0 while the display isn't up. */
static CGSize output_size(void) {
    CGSize none = {0, 0};
    id server = (id)objc_getClass("CAWindowServer");
    if (server) server = send(server, "serverIfRunning");
    id displays = server ? send(server, "displays") : NULL;
    if (!displays || ((unsigned (*)(id, SEL))objc_msgSend)(displays, sel_registerName("count")) == 0) return none;
    id display = ((id (*)(id, SEL, unsigned))objc_msgSend)(displays, sel_registerName("objectAtIndex:"), 0);
    return ((CGRect (*)(id, SEL))objc_msgSend_stret)(display, sel_registerName("bounds")).size;
}

static void set_frame(id layer, float x, float y, float width, float height) {
    CGRect frame = {{x, y}, {width, height}};
    ((void (*)(id, SEL, CGRect))objc_msgSend)(layer, sel_registerName("setFrame:"), frame);
}

static void place_switching_logo(CGSize screen) {
    g_switchingScreen = screen;
    set_frame(g_switchingRoot, 0, 0, screen.width, screen.height);
    set_frame(g_switchingPicture, (float)(int)((screen.width - g_switchingPictureSize.width) / 2),
              (float)(int)((screen.height - g_switchingPictureSize.height) / 2),
              g_switchingPictureSize.width, g_switchingPictureSize.height);
}

static id number(float value) {
    return ((id (*)(id, SEL, float))objc_msgSend)((id)objc_getClass("NSNumber"), sel_registerName("numberWithFloat:"), value);
}

/* A slow pulse, so it doesn't look frozen */
static void pulse(id layer) {
    CFStringRef key = make_cfstr("opacity");
    id animation = ((id (*)(id, SEL, id))objc_msgSend)((id)objc_getClass("CABasicAnimation"),
                                                       sel_registerName("animationWithKeyPath:"), (id)key);
    ((void (*)(id, SEL, id))objc_msgSend)(animation, sel_registerName("setFromValue:"), number(1.0f));
    ((void (*)(id, SEL, id))objc_msgSend)(animation, sel_registerName("setToValue:"), number(0.45f));
    ((void (*)(id, SEL, double))objc_msgSend)(animation, sel_registerName("setDuration:"), 1.2);
    ((void (*)(id, SEL, char))objc_msgSend)(animation, sel_registerName("setAutoreverses:"), 1);
    ((void (*)(id, SEL, float))objc_msgSend)(animation, sel_registerName("setRepeatCount:"), 1000.0f);
    ((void (*)(id, SEL, id, id))objc_msgSend)(layer, sel_registerName("addAnimation:forKey:"), animation, (id)key);
    CFRelease(key);
}

static void *read_switching_logo(void) {
    CFStringRef path = make_cfstr(SWITCHING_LOGO);
    id data = ((id (*)(id, SEL, id))objc_msgSend)((id)objc_getClass("NSData"), sel_registerName("dataWithContentsOfFile:"), (id)path);
    CFRelease(path);
    void *provider = data ? CGDataProviderCreateWithCFData((CFDataRef)data) : NULL;
    if (!provider) return NULL;
    void *image = CGImageCreateWithPNGDataProvider(provider, NULL, true, 0);
    CFRelease(provider);
    return image;
}

static id switching_context_options(void) {
    id options = send((id)objc_getClass("NSMutableDictionary"), "dictionary");
    CFStringRef *ignoresTouches = (CFStringRef *)dlsym((void *)(intptr_t)(-2), "kCAContextIgnoresHitTest");
    if (ignoresTouches && *ignoresTouches) {
        ((void (*)(id, SEL, id, id))objc_msgSend)(options, sel_registerName("setObject:forKey:"),
                                                  (id)kCFBooleanTrue, (id)*ignoresTouches);
    }
    return options;
}

static bool draw_switching_logo(CGSize screen) {
    id contextClass = (id)objc_getClass("CAContext"), layerClass = (id)objc_getClass("CALayer");
    if (!contextClass || !layerClass || !objc_getClass("CATransaction") || !objc_getClass("CABasicAnimation")) return false;
    void *image = read_switching_logo();
    if (!image) return false;

    transaction("begin");
    g_switchingPictureSize.width = (float)CGImageGetWidth(image);
    g_switchingPictureSize.height = (float)CGImageGetHeight(image);
    g_switchingPicture = send(send(layerClass, "alloc"), "init");
    ((void (*)(id, SEL, void *))objc_msgSend)(g_switchingPicture, sel_registerName("setContents:"), image);
    CFRelease(image);

    const float black[4] = {0, 0, 0, 1};
    void *space = CGColorSpaceCreateDeviceRGB();
    void *color = CGColorCreate(space, black);
    g_switchingRoot = send(send(layerClass, "alloc"), "init");
    ((void (*)(id, SEL, void *))objc_msgSend)(g_switchingRoot, sel_registerName("setBackgroundColor:"), color);
    CFRelease(color);
    CFRelease(space);
    ((void (*)(id, SEL, id))objc_msgSend)(g_switchingRoot, sel_registerName("addSublayer:"), g_switchingPicture);
    place_switching_logo(screen);
    pulse(g_switchingPicture);

    g_switchingContext = ((id (*)(id, SEL, id))objc_msgSend)(contextClass, sel_registerName("localContextWithOptions:"),
                                                             switching_context_options());
    if (g_switchingContext) {
        g_switchingContext = send(g_switchingContext, "retain");
        ((void (*)(id, SEL, id))objc_msgSend)(g_switchingContext, sel_registerName("setLayer:"), g_switchingRoot);
        ((void (*)(id, SEL, float))objc_msgSend)(g_switchingContext, sel_registerName("setLevel:"), SWITCHING_LEVEL);
    }
    transaction("commit");
    return g_switchingContext != NULL;
}

static void remove_switching_logo(void) {
    transaction("begin");
    ((void (*)(id, SEL, id))objc_msgSend)(g_switchingContext, sel_registerName("setLayer:"), NULL);
    send(g_switchingContext, "release");
    send(g_switchingPicture, "release");
    send(g_switchingRoot, "release");
    transaction("commit");
    g_switchingContext = g_switchingPicture = g_switchingRoot = NULL;
}

static void switching_tick(CFRunLoopTimerRef timer, void *info) {
    (void)info;
    static int waited = 0, shown = 0;
    void *pool = objc_autoreleasePoolPush();
    CGSize screen = output_size();
    bool up = screen.width > 0 && screen.height > 0;
    if (!g_switchingContext) {
        if (up) {
            if (!draw_switching_logo(screen)) {
                ios4atv_log("Switching: couldn't draw the logo.");
                CFRunLoopTimerInvalidate(timer);
            } else {
                char line[96];
                snprintf(line, sizeof(line), "Switching: showing the logo on %dx%d.", (int)screen.width, (int)screen.height);
                ios4atv_log(line);
            }
        } else if (++waited >= SWITCHING_WAIT_TICKS) {
            ios4atv_log("Switching: the display never came up for the logo.");
            CFRunLoopTimerInvalidate(timer);
        }
    } else if (++shown >= SWITCHING_SHOW_TICKS) {
        remove_switching_logo();
        CFRunLoopTimerInvalidate(timer);
    } else if (up && (screen.width != g_switchingScreen.width || screen.height != g_switchingScreen.height)) {
        /* iOS 6 changed the resolution */
        transaction("begin");
        ((void (*)(id, SEL, char))objc_msgSend)((id)objc_getClass("CATransaction"), sel_registerName("setDisableActions:"), 1);
        place_switching_logo(screen);
        transaction("commit");
    }
    objc_autoreleasePoolPop(pool);
}

static void init_switching_screen(void) {
    if (access(SWITCHING_MARKER, F_OK) != 0) return;
    if (unlink(SWITCHING_MARKER) != 0) return; /* never risk drawing it on every start */
    CFRunLoopTimerRef timer = CFRunLoopTimerCreate(kCFAllocatorDefault, CFAbsoluteTimeGetCurrent() + SWITCHING_TICK,
                                                   SWITCHING_TICK, 0, 0, switching_tick, NULL);
    if (!timer) return;
    CFRunLoopAddTimer(CFRunLoopGetMain(), timer, kCFRunLoopCommonModes);
    CFRelease(timer);
}

__attribute__((constructor))
static void ios4atv_init(void) {
    /* In both modes: this is the one thing backboardd also does for the Apple TV software */
    if (getprogname() && strcmp(getprogname(), "backboardd") == 0) {
        init_switching_screen();
    }

    /* Only activate when booted into iOS 6 mode! (Stored in Preferences so Seatbelt always permits read!) */
    if (access("/var/mobile/Library/Preferences/com.ios4atv.active", F_OK) != 0) {
        return;
    }

    const char *prog = getprogname();
    if (!prog) return;

    /* NEVER spoof hardware identity inside lockdownd, audio routing, FairPlay, or Bluetooth/Wi-Fi daemons */
    if (strcmp(prog, "lockdownd") == 0 ||
        strcmp(prog, "mediaserverd") == 0 ||
        strcmp(prog, "fairplayd.K66") == 0 ||
        strcmp(prog, "securekeyvaultd.K66") == 0 ||
        strcmp(prog, "BTServer") == 0 ||
        strcmp(prog, "BlueTool") == 0 ||
        strcmp(prog, "wifid") == 0 ||
        strcmp(prog, "configd") == 0 ||
        strcmp(prog, "AppleTV") == 0 ||
        strcmp(prog, "ReportCrash") == 0 ||
        strcmp(prog, "tccd") == 0 ||
        strcmp(prog, "sshd") == 0) {
        return;
    }

    void *excSym = dlsym((void *)(intptr_t)(-2), "objc_exception_throw");
    if (excSym) {
        MSHookFunction(excSym, (void *)hook_objc_exception_throw, (void **)&orig_objc_exception_throw);
    }

    if (strcmp(prog, "backboardd") == 0) {
        init_backboardd_hooks();
        return;
    }

    /* Hook MobileGestalt: on iOS 6 armv7, _MGCopyAnswer starts with a 4-byte 'b.w +0' (00 f0 00 b8)
       falling straight into _MGCopyAnswer_internal at +4! Hooking +4 avoids overwriting _MGCopyAnswer_internal!
       This comes first because UIKit and CoreGraphics keep the first device class they are told. */
    uintptr_t mgAddr = (uintptr_t)MGCopyAnswer;
    const uint8_t *mgBytes = (const uint8_t *)(mgAddr & ~(uintptr_t)1);
    if (mgBytes[0] == 0x00 && mgBytes[1] == 0xf0 && mgBytes[2] == 0x00 && mgBytes[3] == 0xb8) {
        mgAddr += 4;
    }
    MSHookFunction((void *)mgAddr, (void *)hook_MGCopyAnswer_internal, (void **)&orig_MGCopyAnswer_internal);
    correct_kept_device_idiom(prog);

    /* Spoof hw.machine -> iPad2,1 and CoreFoundation _CFSetProductName("ipad") so all ~ipad.png / ~ipad.nib
       resources (e.g. SlideshowLandscape~ipad.png, Shared~ipad.artwork) and libhidsupport resolve as iPad! */
    void *sysSym = dlsym((void *)(intptr_t)(-2), "sysctlbyname");
    if (sysSym) {
        MSHookFunction(sysSym, (void *)hook_sysctlbyname, (void **)&orig_sysctlbyname);
    }
    void (*fn_CFSetProductName)(CFStringRef) = (void (*)(CFStringRef))dlsym((void *)(intptr_t)(-2), "_CFSetProductName");
    if (fn_CFSetProductName) {
        CFStringRef ipadProd = make_cfstr("ipad");
        fn_CFSetProductName(ipadProd);
        CFRelease(ipadProd);
    }

    /* Hook liblockdown in SpringBoard / Setup so Apple TV hardware (which has no Albert ActivationState)
       reports Activated cleanly to iOS 6 SpringBoard and Setup.app! */
    void *ldSym = dlsym((void *)(intptr_t)(-2), "lockdown_copy_value");
    if (ldSym) {
        MSHookFunction(ldSym, (void *)hook_lockdown_copy_value, (void **)&orig_lockdown_copy_value);
    }

    /* Before anything asks for the screen size */
    if (strcmp(prog, "SpringBoard") == 0) {
        void *pool = objc_autoreleasePoolPush();
        apply_display_request();
        objc_autoreleasePoolPop(pool);
    } else {
        g_hdmi1024Active = access(DISPLAY_ACTIVE_PATH, F_OK) == 0;
        if (active_marker_says_landscape()) {
            g_landscapeOrientation = read_display_rotation().orientation;
        }
    }
    if (g_hdmi1024Active) {
        init_main_screen_hook();
    }
    if (g_landscapeOrientation) {
        init_landscape_hooks(strcmp(prog, "SpringBoard") == 0);
    }

    MSHookFunction((void *)SCNetworkReachabilityGetFlags, (void *)hook_SCNetworkReachabilityGetFlags,
                   (void **)&orig_SCNetworkReachabilityGetFlags);

    /* Rewrite stashed /var/ios6/root_stash/SystemLibrary/PreferenceBundles/... paths back to canonical
       /System/Library/PreferenceBundles/... (never inside SpringBoard, so IncomingCall/telephony plugins stay skipped!) */
    if (strcmp(prog, "SpringBoard") != 0) {
        void *dlpSym = dlsym((void *)(intptr_t)(-2), "dlopen_preflight");
        if (dlpSym) {
            MSHookFunction(dlpSym, (void *)hook_dlopen_preflight, (void **)&orig_dlopen_preflight);
        }
        MSHookFunction((void *)dlopen, (void *)hook_dlopen, (void **)&orig_dlopen);
    }

    /* Pre-load UIFoundation directly from the dyld shared cache so Seatbelt-sandboxed apps
       never fail NSBundle Info.plist lookup across /private/var/ios6 symlinks! */
    if (objc_getClass("UIScreen") != NULL) {
        dlopen("/System/Library/PrivateFrameworks/UIFoundation.framework/UIFoundation", 1);
    }

    /* Fix black title bars: iOS 6 _UINavigationBarBackground ends up without its image here, at 1280x720 and
       also on a real 1024x768 screen (seen in Settings, whose bars are narrower than that); restore the standard iOS 6 iPad bar artwork cleanly! */
    if (strcmp(prog, "SpringBoard") != 0) {
        Class clsNavBg = objc_getClass("_UINavigationBarBackground");
        if (clsNavBg) {
            MSHookMessageEx(clsNavBg, sel_registerName("updateBackgroundImage"),
                            (IMP)hook_NavBg_update, &orig_NavBg_update);
        }
    }

    if (strcmp(prog, "Preferences") == 0) {
        init_settings_page();
    }

    Class clsUIDevice = objc_getClass("UIDevice");
    if (clsUIDevice) {
        MSHookMessageEx(clsUIDevice, sel_registerName("userInterfaceIdiom"), (IMP)hook_UIDevice_idiom, &orig_UIDevice_idiom);
    }

    if (strcmp(prog, "SpringBoard") == 0) {
        Class clsSB = objc_getClass("SpringBoard");
        if (clsSB) {
            MSHookMessageEx(clsSB, sel_registerName("setBacklightFactor:"),
                            (IMP)hook_SB_setBacklightFactor, &orig_SB_setBacklightFactor);
            MSHookMessageEx(clsSB, sel_registerName("setBacklightFactorPending:"),
                            (IMP)hook_SB_setBacklightFactorPending, &orig_SB_setBacklightFactorPending);
            MSHookMessageEx(clsSB, sel_registerName("setBacklightFactorToZero"),
                            (IMP)hook_SB_noop, &orig_SB_setBacklightZero);
            MSHookMessageEx(clsSB, sel_registerName("setBacklightFactorToZeroAfterDelay"),
                            (IMP)hook_SB_noop, &orig_SB_setBacklightZero);
            MSHookMessageEx(clsSB, sel_registerName("applicationDidFinishLaunching:"),
                            (IMP)hook_SB_didFinishLaunching, &orig_SB_didFinishLaunching);
        }
        Class clsAwayView = objc_getClass("SBAwayView");
        if (clsAwayView) {
            MSHookMessageEx(clsAwayView, sel_registerName("setDimmed:"),
                            (IMP)hook_SBAwayView_setDimmed, &orig_SBAwayView_setDimmed);
        }
        Class clsPlugins = objc_getClass("SBPluginManager");
        if (clsPlugins) {
            MSHookMessageEx(clsPlugins, sel_registerName("loadPluginNamed:"),
                            (IMP)hook_SBPluginManager_loadPluginNamed, &orig_SBPluginManager_loadPluginNamed);
        }
        Class clsAway = objc_getClass("SBAwayController");
        if (clsAway) {
            class_addMethod(clsAway, sel_registerName("bright0nStartPictureFrame"), (IMP)away_start_picture_frame, "v@:");
            class_addMethod(clsAway, sel_registerName("bright0nCheckPictureFrame"), (IMP)away_check_picture_frame, "v@:");
            MSHookMessageEx(clsAway, sel_registerName("frontLocked:withAnimation:automatically:disableLockSound:"),
                            (IMP)hook_SBAway_frontLocked, &orig_SBAway_frontLocked);
            MSHookMessageEx(clsAway, sel_registerName("relockForButtonPress:afterCall:"),
                            (IMP)hook_SBAway_relock, &orig_SBAway_relock);
            MSHookMessageEx(clsAway, sel_registerName("dimScreen:"),
                            (IMP)hook_SBAway_dimScreen, &orig_SBAway_dimScreen);
            MSHookMessageEx(clsAway, sel_registerName("attemptUnlock"),
                            (IMP)hook_SBAway_attemptUnlock, &orig_SBAway_attemptUnlock);
            MSHookMessageEx(clsAway, sel_registerName("unlockWithSound:"),
                            (IMP)hook_SBAway_unlockWithSound, &orig_SBAway_unlockWithSound);
        }
        ios4atv_log("Initialized iOS4aTV hooks inside SpringBoard.");
    } else if (strcmp(prog, "installd") != 0) {
        Class clsScreen = objc_getClass("UIScreen");
        Class clsWindow = objc_getClass("UIWindow");
        if (clsScreen && clsWindow) {
            MSHookMessageEx(clsScreen, sel_registerName("bounds"), (IMP)hook_UIScreen_bounds, &orig_UIScreen_bounds);
            MSHookMessageEx(clsScreen, sel_registerName("applicationFrame"), (IMP)hook_UIScreen_appFrame, &orig_UIScreen_appFrame);
            MSHookMessageEx(clsWindow, sel_registerName("makeKeyAndVisible"),
                            (IMP)hook_UIWindow_makeKeyAndVisible, &orig_UIWindow_makeKeyAndVisible);
        }
        if (strcmp(prog, "Setup") == 0) {
            ios4atv_log("Initialized iOS4aTV hooks (with 1024x768->960x720 fit) inside Setup.");
        }
    } else {
        ios4atv_log("Initialized iOS4aTV hooks inside installd.");
    }
}
