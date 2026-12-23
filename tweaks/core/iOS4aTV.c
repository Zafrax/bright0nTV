#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
extern bool CFBooleanGetValue(CFBooleanRef boolean);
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
extern void objc_msgSend_stret(void *retAddr, id self, SEL op, ...);

/* System & Substrate */
extern const char *getprogname(void);
extern void syslog(int priority, const char *message, ...);
extern void *dlopen(const char *path, int mode);
extern void *dlsym(void *handle, const char *symbol);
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

static CFTypeRef (*orig_MGCopyAnswer_internal)(CFStringRef, uint32_t *) = NULL;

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

static CFTypeRef hook_MGCopyAnswer_internal(CFStringRef prop, uint32_t *outErr) {
    if (outErr) *outErr = 0;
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
            int b = gestalt_override_bool(key);
            if (b == 1) return CFRetain(kCFBooleanTrue);
            if (b == 0) return CFRetain(kCFBooleanFalse);
        }
    }
    return orig_MGCopyAnswer_internal ? orig_MGCopyAnswer_internal(prop, outErr) : NULL;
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
static CFIndex (*orig_IOHIDEventGetIntegerValue)(IOHIDEventRef, uint32_t) = NULL;
static CFIndex (*orig_IOHIDEventGetIntegerValueWithOptions)(IOHIDEventRef, uint32_t, uint32_t) = NULL;

static CFIndex hook_IOHIDEventGetIntegerValue(IOHIDEventRef event, uint32_t field) {
    CFIndex val = orig_IOHIDEventGetIntegerValue(event, field);
    if (field == 0x30001 /* kIOHIDEventFieldKeyboardUsage */ && val == 0xB8 /* Eject */ &&
        event && fn_IOHIDEventGetType && fn_IOHIDEventGetType(event) == 3 /* kIOHIDEventTypeKeyboard */ &&
        orig_IOHIDEventGetIntegerValue(event, 0x30000 /* UsagePage */) == 0x0C /* Consumer */ &&
        access("/var/mobile/Library/Preferences/com.ios4atv.active", F_OK) == 0) {
        return 0x40; /* kHIDUsage_Csmr_Menu (Home Button) */
    }
    return val;
}

static CFIndex hook_IOHIDEventGetIntegerValueWithOptions(IOHIDEventRef event, uint32_t field, uint32_t options) {
    CFIndex val = orig_IOHIDEventGetIntegerValueWithOptions(event, field, options);
    if (field == 0x30001 && val == 0xB8 &&
        event && fn_IOHIDEventGetType && fn_IOHIDEventGetType(event) == 3 &&
        orig_IOHIDEventGetIntegerValueWithOptions(event, 0x30000, options) == 0x0C &&
        access("/var/mobile/Library/Preferences/com.ios4atv.active", F_OK) == 0) {
        return 0x40; /* kHIDUsage_Csmr_Menu (Home Button) */
    }
    return val;
}

static void init_backboardd_hooks(void) {
    Class clsDisp = objc_getClass("CAWindowServerDisplay");
    if (clsDisp) {
        MSHookMessageEx(clsDisp, sel_registerName("setBlanked:"), (IMP)hook_CAWSD_setBlanked, &orig_CAWSD_setBlanked);
        MSHookMessageEx(clsDisp, sel_registerName("bounds"), (IMP)hook_CAWSD_bounds, &orig_CAWSD_bounds);
        ios4atv_log("Hooked CAWindowServerDisplay (never-blank HDMI + orientation control).");
    }
    MSHookFunction((void *)launch_msg, (void *)hook_launch_msg, (void **)&orig_launch_msg);
    ios4atv_log("Hooked launch_msg in backboardd for iPad2,1 dyld shared cache injection.");

    fn_IOHIDEventGetType = (uint32_t (*)(IOHIDEventRef))dlsym((void *)(intptr_t)(-2), "IOHIDEventGetType");
    void *getIntSym = dlsym((void *)(intptr_t)(-2), "IOHIDEventGetIntegerValue");
    void *getIntOptSym = dlsym((void *)(intptr_t)(-2), "IOHIDEventGetIntegerValueWithOptions");
    if (fn_IOHIDEventGetType && getIntSym) {
        MSHookFunction(getIntSym, (void *)hook_IOHIDEventGetIntegerValue, (void **)&orig_IOHIDEventGetIntegerValue);
    }
    if (fn_IOHIDEventGetType && getIntOptSym) {
        MSHookFunction(getIntOptSym, (void *)hook_IOHIDEventGetIntegerValueWithOptions, (void **)&orig_IOHIDEventGetIntegerValueWithOptions);
    }
    ios4atv_log("Hooked IOHIDEventGetIntegerValue in backboardd (Eject 0x0C/0xB8 -> Home 0x0C/0x40).");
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

static IMP orig_SBAway_dimScreen = NULL;
static void hook_SBAway_dimScreen(id self, SEL _cmd, char animated) {
    /* Instead of blanking HDMI when idle, lock to Lock Screen and (when available) start Picture Frame! */
    char locked = ((char (*)(id, SEL))objc_msgSend)(self, sel_registerName("isLocked"));
    if (!locked) {
        ((void (*)(id, SEL))objc_msgSend)(self, sel_registerName("lock"));
    }
    char canSlide = ((char (*)(id, SEL))objc_msgSend)(self, sel_registerName("shouldShowSlideshowButton"));
    if (canSlide) {
        ((void (*)(id, SEL))objc_msgSend)(self, sel_registerName("handleSlideshowHardwareButton"));
        ios4atv_log("Idle timeout -> started iOS 6 Lock Screen Picture Frame slideshow (HDMI kept active).");
    }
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
        if (!g_useFourThreeForCurrentProcess) {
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
        /* Scale 1024x768 -> 960x720 (0.9375x) or Portrait 768x1024 -> 540x720 (0.703125x) centered inside 1280x720 */
        float s = g_usePortraitPadForCurrentProcess ? 0.703125f : 0.9375f;
        CGAffineTransform scale = CGAffineTransformMakeScale(s, s);
        ((void (*)(id, SEL, CGAffineTransform))objc_msgSend)(self, sel_registerName("setTransform:"), scale);
        CGPoint center = { 640.0f, 360.0f };
        id scr = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("UIScreen"), sel_registerName("mainScreen"));
        if (scr && orig_UIScreen_bounds) {
            CGRect cur = ((CGRect (*)(id, SEL))orig_UIScreen_bounds)(scr, sel_registerName("bounds"));
            center.x = cur.size.width * 0.5f;
            center.y = cur.size.height * 0.5f;
        }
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

static void *(*orig_dlopen)(const char *path, int mode) = NULL;
static void *hook_dlopen(const char *path, int mode) {
    void *h = orig_dlopen ? orig_dlopen(path, mode) : NULL;
    if (h) return h;
    char canon[512];
    if (orig_dlopen && map_stashed_to_canonical(path, canon, sizeof(canon))) {
        return orig_dlopen(canon, mode);
    }
    return NULL;
}

static IMP orig_NavBg_update = NULL;
static void hook_NavBg_update(id self, SEL _cmd) {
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

__attribute__((constructor))
static void ios4atv_init(void) {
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

    /* Hook MobileGestalt: on iOS 6 armv7, _MGCopyAnswer starts with a 4-byte 'b.w +0' (00 f0 00 b8)
       falling straight into _MGCopyAnswer_internal at +4! Hooking +4 avoids overwriting _MGCopyAnswer_internal! */
    uintptr_t mgAddr = (uintptr_t)MGCopyAnswer;
    const uint8_t *mgBytes = (const uint8_t *)(mgAddr & ~(uintptr_t)1);
    if (mgBytes[0] == 0x00 && mgBytes[1] == 0xf0 && mgBytes[2] == 0x00 && mgBytes[3] == 0xb8) {
        mgAddr += 4;
    }
    MSHookFunction((void *)mgAddr, (void *)hook_MGCopyAnswer_internal, (void **)&orig_MGCopyAnswer_internal);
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

    /* Fix black title bars on 1280px widescreen: iOS 6 _UINavigationBarBackground drops its image
       when bar width exceeds iPad's 1024px; restore the standard iOS 6 iPad bar artwork cleanly! */
    if (strcmp(prog, "SpringBoard") != 0) {
        Class clsNavBg = objc_getClass("_UINavigationBarBackground");
        if (clsNavBg) {
            MSHookMessageEx(clsNavBg, sel_registerName("updateBackgroundImage"),
                            (IMP)hook_NavBg_update, &orig_NavBg_update);
        }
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
        }
        Class clsAwayView = objc_getClass("SBAwayView");
        if (clsAwayView) {
            MSHookMessageEx(clsAwayView, sel_registerName("setDimmed:"),
                            (IMP)hook_SBAwayView_setDimmed, &orig_SBAwayView_setDimmed);
        }
        Class clsAway = objc_getClass("SBAwayController");
        if (clsAway) {
            MSHookMessageEx(clsAway, sel_registerName("dimScreen:"),
                            (IMP)hook_SBAway_dimScreen, &orig_SBAway_dimScreen);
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
