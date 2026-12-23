#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>

typedef const void *CFTypeRef;
typedef const struct __CFAllocator *CFAllocatorRef;
typedef const struct __CFString *CFStringRef;
extern const CFAllocatorRef kCFAllocatorDefault;
extern CFStringRef CFStringCreateWithCString(CFAllocatorRef alloc, const char *cStr, uint32_t encoding);
extern bool CFStringGetCString(CFStringRef theString, char *buffer, long bufferSize, uint32_t encoding);
extern void CFRelease(CFTypeRef cf);
#define kCFStringEncodingUTF8 0x08000100

typedef struct { float x, y; } CGPoint;
typedef struct { float width, height; } CGSize;
typedef struct { CGPoint origin; CGSize size; } CGRect;

typedef struct objc_class *Class;
typedef struct objc_object *id;
typedef struct objc_selector *SEL;
typedef id (*IMP)(id, SEL, ...);

struct objc_super {
    id receiver;
    Class super_class;
};

extern Class objc_getClass(const char *name);
extern Class objc_allocateClassPair(Class superclass, const char *name, size_t extraBytes);
extern void objc_registerClassPair(Class cls);
extern bool class_addMethod(Class cls, SEL name, IMP imp, const char *types);
extern SEL sel_registerName(const char *str);
extern id objc_msgSend(id self, SEL op, ...);
extern id objc_msgSendSuper2(struct objc_super *super, SEL op, ...);
extern void objc_msgSend_stret(void *retAddr, id self, SEL op, ...);
extern int UIApplicationMain(int argc, char *argv[], id principalClassName, id delegateClassName);

#define PREFS_PATH "/var/mobile/Library/Preferences/com.ios4atv.prefs.plist"

typedef struct {
    char name[128];
    char bundleID[128];
} AppEntry;

static AppEntry g_apps[128];
static int g_appCount = 0;
static id g_window = NULL;

static id nsstr(const char *s) {
    return (id)CFStringCreateWithCString(kCFAllocatorDefault, s, kCFStringEncodingUTF8);
}

static id load_prefs_mutable(void) {
    Class clsMD = objc_getClass("NSMutableDictionary");
    id path = nsstr(PREFS_PATH);
    id d = ((id (*)(id, SEL, id))objc_msgSend)((id)clsMD, sel_registerName("dictionaryWithContentsOfFile:"), path);
    if (!d) {
        d = ((id (*)(id, SEL))objc_msgSend)((id)clsMD, sel_registerName("dictionary"));
    }
    return d;
}

static void save_prefs(id dict) {
    id path = nsstr(PREFS_PATH);
    ((char (*)(id, SEL, id, char))objc_msgSend)(dict, sel_registerName("writeToFile:atomically:"), path, 1);
    chmod(PREFS_PATH, 0644);
}

static void add_app_from_dir(const char *appPath) {
    if (g_appCount >= 128) return;
    char plistPath[512];
    snprintf(plistPath, sizeof(plistPath), "%s/Info.plist", appPath);
    Class clsDict = objc_getClass("NSDictionary");
    id info = ((id (*)(id, SEL, id))objc_msgSend)((id)clsDict, sel_registerName("dictionaryWithContentsOfFile:"), nsstr(plistPath));
    if (!info) return;

    id bid = ((id (*)(id, SEL, id))objc_msgSend)(info, sel_registerName("objectForKey:"), nsstr("CFBundleIdentifier"));
    if (!bid) return;

    char bidStr[128] = {0};
    if (!CFStringGetCString((CFStringRef)bid, bidStr, sizeof(bidStr), kCFStringEncodingUTF8)) return;
    if (strcmp(bidStr, "com.ios4atv.switcher") == 0 || strcmp(bidStr, "com.apple.purplebuddy") == 0) return;

    /* Check SBAppTags hidden */
    id tags = ((id (*)(id, SEL, id))objc_msgSend)(info, sel_registerName("objectForKey:"), nsstr("SBAppTags"));
    if (tags) {
        char hidden = ((char (*)(id, SEL, id))objc_msgSend)(tags, sel_registerName("containsObject:"), nsstr("hidden"));
        if (hidden) return;
    }

    id dname = ((id (*)(id, SEL, id))objc_msgSend)(info, sel_registerName("objectForKey:"), nsstr("CFBundleDisplayName"));
    if (!dname) dname = ((id (*)(id, SEL, id))objc_msgSend)(info, sel_registerName("objectForKey:"), nsstr("CFBundleName"));

    char nameStr[128] = {0};
    if (!dname || !CFStringGetCString((CFStringRef)dname, nameStr, sizeof(nameStr), kCFStringEncodingUTF8) || !nameStr[0]) {
        strncpy(nameStr, bidStr, sizeof(nameStr) - 1);
    }

    strncpy(g_apps[g_appCount].name, nameStr, sizeof(g_apps[0].name) - 1);
    strncpy(g_apps[g_appCount].bundleID, bidStr, sizeof(g_apps[0].bundleID) - 1);
    g_appCount++;
}

static void scan_installed_apps(void) {
    g_appCount = 0;
    /* 1. User sideloaded apps in /var/mobile/Applications/<UUID>/<App>.app */
    DIR *ud = opendir("/var/mobile/Applications");
    if (ud) {
        struct dirent *ue;
        while ((ue = readdir(ud)) != NULL) {
            if (ue->d_name[0] == '.') continue;
            char sub[384];
            snprintf(sub, sizeof(sub), "/var/mobile/Applications/%s", ue->d_name);
            DIR *sd = opendir(sub);
            if (sd) {
                struct dirent *se;
                while ((se = readdir(sd)) != NULL) {
                    size_t l = strlen(se->d_name);
                    if (l > 4 && strcmp(se->d_name + l - 4, ".app") == 0) {
                        char ap[512];
                        snprintf(ap, sizeof(ap), "%s/%s", sub, se->d_name);
                        add_app_from_dir(ap);
                    }
                }
                closedir(sd);
            }
        }
        closedir(ud);
    }
    /* 2. System apps in /Applications/*.app */
    DIR *ad = opendir("/Applications");
    if (ad) {
        struct dirent *ae;
        while ((ae = readdir(ad)) != NULL) {
            size_t l = strlen(ae->d_name);
            if (l > 4 && strcmp(ae->d_name + l - 4, ".app") == 0) {
                char ap[512];
                snprintf(ap, sizeof(ap), "/Applications/%s", ae->d_name);
                add_app_from_dir(ap);
            }
        }
        closedir(ad);
    }
}

/* SwitchRootVC (UITableViewController subclass) */
static void vc_viewDidLoad(id self, SEL _cmd) {
    struct objc_super sup = { self, objc_getClass("UITableViewController") };
    ((void (*)(struct objc_super *, SEL))objc_msgSendSuper2)(&sup, _cmd);
    ((void (*)(id, SEL, id))objc_msgSend)(self, sel_registerName("setTitle:"), nsstr("iOS4aTV Control Center"));
    scan_installed_apps();
}

static int vc_numberOfSections(id self, SEL _cmd, id tv) {
    return 3;
}

static int vc_numberOfRows(id self, SEL _cmd, id tv, int section) {
    if (section == 0) return 2;
    if (section == 1) return 1;
    return g_appCount;
}

static id vc_titleForHeader(id self, SEL _cmd, id tv, int section) {
    if (section == 0) return nsstr("Operating System Switcher");
    if (section == 1) return nsstr("Global 16:9 / 4:3 Display Mode");
    return nsstr("Per-App 4:3 iPad Mode (1024x768 Pillarboxed)");
}

static id vc_cellForRow(id self, SEL _cmd, id tv, id indexPath) {
    int section = ((int (*)(id, SEL))objc_msgSend)(indexPath, sel_registerName("section"));
    int row = ((int (*)(id, SEL))objc_msgSend)(indexPath, sel_registerName("row"));

    id reuse = nsstr("Cell");
    id cell = ((id (*)(id, SEL, id))objc_msgSend)(tv, sel_registerName("dequeueReusableCellWithIdentifier:"), reuse);
    if (!cell) {
        Class clsCell = objc_getClass("UITableViewCell");
        cell = ((id (*)(id, SEL))objc_msgSend)((id)clsCell, sel_registerName("alloc"));
        /* UITableViewCellStyleSubtitle = 3 */
        cell = ((id (*)(id, SEL, int, id))objc_msgSend)(cell, sel_registerName("initWithStyle:reuseIdentifier:"), 3, reuse);
    }

    id textLbl = ((id (*)(id, SEL))objc_msgSend)(cell, sel_registerName("textLabel"));
    id detailLbl = ((id (*)(id, SEL))objc_msgSend)(cell, sel_registerName("detailTextLabel"));
    ((void (*)(id, SEL, int))objc_msgSend)(cell, sel_registerName("setAccessoryType:"), 0);

    id prefs = load_prefs_mutable();

    if (section == 0) {
        if (row == 0) {
            ((void (*)(id, SEL, id))objc_msgSend)(textLbl, sel_registerName("setText:"), nsstr("Switch to Apple TV (tvOS 5.3)"));
            ((void (*)(id, SEL, id))objc_msgSend)(detailLbl, sel_registerName("setText:"), nsstr("Instant live switch back to Apple TV (~3 seconds, no reboot)"));
            ((void (*)(id, SEL, int))objc_msgSend)(cell, sel_registerName("setAccessoryType:"), 1);
        } else {
            ((void (*)(id, SEL, id))objc_msgSend)(textLbl, sel_registerName("setText:"), nsstr("Re-run iOS 6 Setup.app"));
            ((void (*)(id, SEL, id))objc_msgSend)(detailLbl, sel_registerName("setText:"), nsstr("Resets SetupDone flag to walk through Welcome to iPad"));
        }
    } else if (section == 1) {
        id vGlob = ((id (*)(id, SEL, id))objc_msgSend)(prefs, sel_registerName("objectForKey:"), nsstr("GlobalFourThree"));
        char is43 = vGlob ? ((char (*)(id, SEL))objc_msgSend)(vGlob, sel_registerName("boolValue")) : 0;
        ((void (*)(id, SEL, id))objc_msgSend)(textLbl, sel_registerName("setText:"),
            nsstr(is43 ? "Force 4:3 iPad Fit for All Apps: ON" : "Native 16:9 Widescreen (1280x720): ACTIVE"));
        ((void (*)(id, SEL, id))objc_msgSend)(detailLbl, sel_registerName("setText:"),
            nsstr("Tap to toggle between 16:9 fullscreen and global 4:3 (960x720)"));
        ((void (*)(id, SEL, int))objc_msgSend)(cell, sel_registerName("setAccessoryType:"), is43 ? 3 : 0);
    } else if (row >= 0 && row < g_appCount) {
        char title[256];
        snprintf(title, sizeof(title), "%s", g_apps[row].name);
        ((void (*)(id, SEL, id))objc_msgSend)(textLbl, sel_registerName("setText:"), nsstr(title));
        ((void (*)(id, SEL, id))objc_msgSend)(detailLbl, sel_registerName("setText:"), nsstr(g_apps[row].bundleID));

        id appsDict = ((id (*)(id, SEL, id))objc_msgSend)(prefs, sel_registerName("objectForKey:"), nsstr("FourThreeApps"));
        char app43 = 0;
        if (appsDict) {
            id v = ((id (*)(id, SEL, id))objc_msgSend)(appsDict, sel_registerName("objectForKey:"), nsstr(g_apps[row].bundleID));
            if (v) app43 = ((char (*)(id, SEL))objc_msgSend)(v, sel_registerName("boolValue"));
        }
        /* UITableViewCellAccessoryCheckmark = 3 */
        ((void (*)(id, SEL, int))objc_msgSend)(cell, sel_registerName("setAccessoryType:"), app43 ? 3 : 0);
    }
    return cell;
}

static void show_alert(const char *title, const char *msg) {
    Class clsAlert = objc_getClass("UIAlertView");
    if (!clsAlert) return;
    id a = ((id (*)(id, SEL))objc_msgSend)((id)clsAlert, sel_registerName("alloc"));
    a = ((id (*)(id, SEL, id, id, id, id, id))objc_msgSend)(
        a, sel_registerName("initWithTitle:message:delegate:cancelButtonTitle:otherButtonTitles:"),
        nsstr(title), nsstr(msg), NULL, nsstr("OK"), NULL);
    ((void (*)(id, SEL))objc_msgSend)(a, sel_registerName("show"));
}

static void vc_didSelectRow(id self, SEL _cmd, id tv, id indexPath) {
    ((void (*)(id, SEL, id, char))objc_msgSend)(tv, sel_registerName("deselectRowAtIndexPath:animated:"), indexPath, 1);
    int section = ((int (*)(id, SEL))objc_msgSend)(indexPath, sel_registerName("section"));
    int row = ((int (*)(id, SEL))objc_msgSend)(indexPath, sel_registerName("row"));

    if (section == 0) {
        if (row == 0) {
            show_alert("Switching to Apple TV...", "Live-switching back to Apple TV 5.3 now (~3 seconds, no reboot).");
            pid_t pid = fork();
            if (pid == 0) {
                execl("/usr/local/bin/ios4atv-switch", "ios4atv-switch", "tvos", NULL);
                _exit(1);
            }
        } else {
            show_alert("Launching Setup.app...", "Resetting SetupDone and respringing into Welcome to iPad...");
            pid_t pid = fork();
            if (pid == 0) {
                execl("/bin/sh", "sh", "-c", "/usr/local/bin/ios4atv-switch reset-setup && sleep 1 && killall backboardd SpringBoard", NULL);
                _exit(1);
            }
        }
        return;
    }

    Class clsNum = objc_getClass("NSNumber");
    Class clsMD = objc_getClass("NSMutableDictionary");
    id prefs = load_prefs_mutable();

    if (section == 1) {
        id vGlob = ((id (*)(id, SEL, id))objc_msgSend)(prefs, sel_registerName("objectForKey:"), nsstr("GlobalFourThree"));
        char cur = vGlob ? ((char (*)(id, SEL))objc_msgSend)(vGlob, sel_registerName("boolValue")) : 0;
        id next = ((id (*)(id, SEL, char))objc_msgSend)((id)clsNum, sel_registerName("numberWithBool:"), !cur);
        ((void (*)(id, SEL, id, id))objc_msgSend)(prefs, sel_registerName("setObject:forKey:"), next, nsstr("GlobalFourThree"));
        save_prefs(prefs);
        ((void (*)(id, SEL))objc_msgSend)(tv, sel_registerName("reloadData"));
    } else if (row >= 0 && row < g_appCount) {
        id appsDict = ((id (*)(id, SEL, id))objc_msgSend)(prefs, sel_registerName("objectForKey:"), nsstr("FourThreeApps"));
        id mutApps = appsDict
            ? ((id (*)(id, SEL, id))objc_msgSend)((id)clsMD, sel_registerName("dictionaryWithDictionary:"), appsDict)
            : ((id (*)(id, SEL))objc_msgSend)((id)clsMD, sel_registerName("dictionary"));
        id key = nsstr(g_apps[row].bundleID);
        id v = ((id (*)(id, SEL, id))objc_msgSend)(mutApps, sel_registerName("objectForKey:"), key);
        char cur = v ? ((char (*)(id, SEL))objc_msgSend)(v, sel_registerName("boolValue")) : 0;
        id next = ((id (*)(id, SEL, char))objc_msgSend)((id)clsNum, sel_registerName("numberWithBool:"), !cur);
        ((void (*)(id, SEL, id, id))objc_msgSend)(mutApps, sel_registerName("setObject:forKey:"), next, key);
        ((void (*)(id, SEL, id, id))objc_msgSend)(prefs, sel_registerName("setObject:forKey:"), mutApps, nsstr("FourThreeApps"));
        save_prefs(prefs);
        ((void (*)(id, SEL))objc_msgSend)(tv, sel_registerName("reloadData"));
    }
}

static char vc_shouldAutorotate(id self, SEL _cmd, int interfaceOrientation) {
    return 1;
}

/* SwitchAppDelegate */
static char app_didFinishLaunching(id self, SEL _cmd, id app, id opts) {
    Class clsScreen = objc_getClass("UIScreen");
    Class clsWin = objc_getClass("UIWindow");
    Class clsNav = objc_getClass("UINavigationController");
    Class clsVC = objc_getClass("SwitchRootVC");

    id scr = ((id (*)(id, SEL))objc_msgSend)((id)clsScreen, sel_registerName("mainScreen"));
    CGRect bounds = ((CGRect (*)(id, SEL))objc_msgSend_stret)(scr, sel_registerName("bounds"));

    g_window = ((id (*)(id, SEL))objc_msgSend)((id)clsWin, sel_registerName("alloc"));
    g_window = ((id (*)(id, SEL, CGRect))objc_msgSend)(g_window, sel_registerName("initWithFrame:"), bounds);

    /* UITableViewStyleGrouped = 1 */
    id rootVC = ((id (*)(id, SEL))objc_msgSend)((id)clsVC, sel_registerName("alloc"));
    rootVC = ((id (*)(id, SEL, int))objc_msgSend)(rootVC, sel_registerName("initWithStyle:"), 1);

    id nav = ((id (*)(id, SEL))objc_msgSend)((id)clsNav, sel_registerName("alloc"));
    nav = ((id (*)(id, SEL, id))objc_msgSend)(nav, sel_registerName("initWithRootViewController:"), rootVC);

    ((void (*)(id, SEL, id))objc_msgSend)(g_window, sel_registerName("setRootViewController:"), nav);
    ((void (*)(id, SEL))objc_msgSend)(g_window, sel_registerName("makeKeyAndVisible"));
    return 1;
}

int main(int argc, char *argv[]) {
    Class clsVC = objc_allocateClassPair(objc_getClass("UITableViewController"), "SwitchRootVC", 0);
    class_addMethod(clsVC, sel_registerName("viewDidLoad"), (IMP)vc_viewDidLoad, "v@:");
    class_addMethod(clsVC, sel_registerName("numberOfSectionsInTableView:"), (IMP)vc_numberOfSections, "i@:@");
    class_addMethod(clsVC, sel_registerName("tableView:numberOfRowsInSection:"), (IMP)vc_numberOfRows, "i@:@i");
    class_addMethod(clsVC, sel_registerName("tableView:titleForHeaderInSection:"), (IMP)vc_titleForHeader, "@@:@i");
    class_addMethod(clsVC, sel_registerName("tableView:cellForRowAtIndexPath:"), (IMP)vc_cellForRow, "@@:@@");
    class_addMethod(clsVC, sel_registerName("tableView:didSelectRowAtIndexPath:"), (IMP)vc_didSelectRow, "v@:@@");
    class_addMethod(clsVC, sel_registerName("shouldAutorotateToInterfaceOrientation:"), (IMP)vc_shouldAutorotate, "c@:i");
    objc_registerClassPair(clsVC);

    Class clsDel = objc_allocateClassPair(objc_getClass("NSObject"), "SwitchAppDelegate", 0);
    class_addMethod(clsDel, sel_registerName("application:didFinishLaunchingWithOptions:"), (IMP)app_didFinishLaunching, "c@:@@");
    objc_registerClassPair(clsDel);

    return UIApplicationMain(argc, argv, NULL, nsstr("SwitchAppDelegate"));
}
