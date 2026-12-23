#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* CoreFoundation minimal declarations */
typedef const void *CFTypeRef;
typedef const struct __CFAllocator *CFAllocatorRef;
typedef const struct __CFString *CFStringRef;
typedef const struct __CFData *CFDataRef;
typedef const struct __CFNumber *CFNumberRef;
typedef const struct __CFDictionary *CFDictionaryRef;
typedef struct __CFMessagePort *CFMessagePortRef;
typedef long CFIndex;
typedef double CFTimeInterval;

extern const CFAllocatorRef kCFAllocatorDefault;
extern CFStringRef CFStringCreateWithCString(CFAllocatorRef alloc, const char *cStr, uint32_t encoding);
extern const void *CFDictionaryGetValue(CFDictionaryRef theDict, const void *key);
extern bool CFNumberGetValue(CFNumberRef number, CFIndex theType, void *valuePtr);
extern const uint8_t *CFDataGetBytePtr(CFDataRef theData);
extern CFIndex CFDataGetLength(CFDataRef theData);
extern CFDataRef CFDataCreate(CFAllocatorRef allocator, const uint8_t *bytes, CFIndex length);
extern CFMessagePortRef CFMessagePortCreateRemote(CFAllocatorRef allocator, CFStringRef name);
extern int32_t CFMessagePortSendRequest(CFMessagePortRef remote, int32_t msgid, CFDataRef data,
                                        CFTimeInterval sendTimeout, CFTimeInterval rcvTimeout,
                                        CFStringRef replyMode, CFDataRef *returnData);
extern bool CFMessagePortIsValid(CFMessagePortRef ms);
extern void CFMessagePortInvalidate(CFMessagePortRef ms);
extern void CFRelease(CFTypeRef cf);

#define kCFStringEncodingUTF8 0x08000100
#define kCFNumberSInt32Type 3

/* dyld & stdlib */
extern const char *getprogname(void);
extern void syslog(int priority, const char *message, ...);
extern uint32_t _dyld_image_count(void);
extern const char *_dyld_get_image_name(uint32_t image_index);
extern intptr_t _dyld_get_image_vmaddr_slide(uint32_t image_index);

/* Objective-C runtime */
typedef struct objc_class *Class;
typedef struct objc_object *id;
typedef struct objc_selector *SEL;
typedef id (*IMP)(id, SEL, ...);

extern Class objc_getClass(const char *name);
extern SEL sel_registerName(const char *str);
extern id objc_msgSend(id self, SEL op, ...);

/* Cydia Substrate */
extern void MSHookFunction(void *symbol, void *replace, void **result);
extern void MSHookMessageEx(Class _class, SEL message, IMP hook, IMP *old);

/* IOKit IOHIDUserDevice */
typedef struct __IOHIDUserDevice *IOHIDUserDeviceRef;
typedef int32_t IOReturn;
extern IOHIDUserDeviceRef IOHIDUserDeviceCreate(CFAllocatorRef allocator, CFDictionaryRef properties);
extern IOReturn IOHIDUserDeviceHandleReport(IOHIDUserDeviceRef device, const uint8_t *report, CFIndex reportLength);

static void bt_log(const char *msg) {
    syslog(5, "BTMouseEnabler: %s", msg);
    FILE *f = fopen("/tmp/btmouse.log", "a");
    if (f) {
        fprintf(f, "%s\n", msg);
        fclose(f);
    }
}

/* =========================================================================
 * PART 1: BTServer hooks (enable HID Mice + bridge reports to MouseSupport)
 * ========================================================================= */

typedef void (*HidService_isServiceSupported_t)(void *self, void *btDevice, uint8_t *outSupported);
typedef int (*BTDevice_getCoD_t)(void *btDevice, uint32_t *outCoD);
typedef int (*BTDevice_getType_t)(void *btDevice);

static HidService_isServiceSupported_t orig_HidService_isServiceSupported = NULL;
static BTDevice_getCoD_t fn_BTDevice_getCoD = NULL;
static BTDevice_getType_t fn_BTDevice_getType = NULL;

static void hook_HidService_isServiceSupported(void *self, void *btDevice, uint8_t *outSupported) {
    orig_HidService_isServiceSupported(self, btDevice, outSupported);
    if (outSupported && !(*outSupported) && btDevice) {
        uint32_t cod = 0;
        int type = fn_BTDevice_getType ? fn_BTDevice_getType(btDevice) : 0;
        int hasCod = fn_BTDevice_getCoD ? fn_BTDevice_getCoD(btDevice, &cod) : 0;
        /* Major class 0x0500 (Peripheral), Minor 0x80 (Pointing) or 0xC0 (Combo), or type 0x19 (Mouse) */
        if ((hasCod == 1 && (cod & 0x1f00) == 0x0500 && (cod & 0xc0) != 0) || type == 0x19) {
            *outSupported = 1;
            char buf[128];
            snprintf(buf, sizeof(buf), "[BTServer] Enabled HID support for Mouse/Combo (CoD=0x%x, type=%d)", cod, type);
            bt_log(buf);
        }
    }
}

typedef struct {
    IOHIDUserDeviceRef dev;
    int32_t vendorID;
    int32_t productID;
    bool isMouse;
    bool hasReportID;
    uint8_t mouseReportID;
    int loggedPackets;
} TrackedHIDDevice;

#define MAX_TRACKED_HID 8
static TrackedHIDDevice g_tracked[MAX_TRACKED_HID];
static int g_nextMouseSlot = 0;

/* Scan HID Report Descriptor for Usage Page (Generic Desktop 0x01) + Usage (Mouse 0x02) */
static bool parse_mouse_descriptor(const uint8_t *desc, CFIndex len, bool *outHasReportID, uint8_t *outReportID) {
    bool inGenericDesktop = false;
    bool inMouseCollection = false;
    bool sawReportID = false;
    uint8_t currentReportID = 0;
    uint8_t foundMouseID = 0;
    bool foundMouse = false;

    CFIndex i = 0;
    while (i < len) {
        uint8_t b = desc[i++];
        if (b == 0xfe) { /* long item */
            if (i + 1 < len) {
                uint8_t dlen = desc[i];
                i += 2 + dlen;
            }
            continue;
        }
        uint8_t bSize = b & 0x03;
        if (bSize == 3) bSize = 4;
        uint8_t bTypeTag = b & 0xfc;
        uint32_t val = 0;
        if (i + bSize > len) break;
        for (uint8_t k = 0; k < bSize; k++) {
            val |= ((uint32_t)desc[i + k]) << (8 * k);
        }
        i += bSize;

        if (bTypeTag == 0x04) { /* Usage Page */
            inGenericDesktop = (val == 0x01);
        } else if (bTypeTag == 0x08) { /* Usage */
            if (inGenericDesktop && val == 0x02) {
                inMouseCollection = true;
                foundMouse = true;
            } else if (inGenericDesktop && val == 0x06) {
                inMouseCollection = false;
            }
        } else if (bTypeTag == 0x84) { /* Report ID */
            sawReportID = true;
            currentReportID = (uint8_t)val;
            if (inMouseCollection && foundMouseID == 0) {
                foundMouseID = currentReportID;
            }
        }
    }
    *outHasReportID = sawReportID;
    *outReportID = foundMouseID;
    return foundMouse;
}

typedef struct __attribute__((packed)) {
    float x;
    float y;
    uint32_t buttons;
    uint8_t absolute;
    uint8_t pad[3];
} MSMouseEvent;

static CFMessagePortRef g_msPort = NULL;
static bool g_cursorEnabled = false;

static void send_to_mousesupport(float dx, float dy, uint32_t buttons) {
    if (g_msPort && !CFMessagePortIsValid(g_msPort)) {
        CFRelease(g_msPort);
        g_msPort = NULL;
        g_cursorEnabled = false;
    }
    if (!g_msPort) {
        CFStringRef portName = CFStringCreateWithCString(kCFAllocatorDefault, "jp.ashikase.mousesupport", kCFStringEncodingUTF8);
        if (portName) {
            g_msPort = CFMessagePortCreateRemote(kCFAllocatorDefault, portName);
            CFRelease(portName);
        }
    }
    if (!g_msPort) return;

    if (!g_cursorEnabled) {
        uint8_t en = 1;
        CFDataRef enData = CFDataCreate(kCFAllocatorDefault, &en, 1);
        if (enData) {
            /* 0 = success, -1 = SendTimeout (busy animating), -3 = IsInvalid, -4 = TransportError */
            int32_t errEn = CFMessagePortSendRequest(g_msPort, 1, enData, 0.01, 0.0, NULL, NULL);
            CFRelease(enData);
            if (errEn == -3 || errEn == -4) {
                CFMessagePortInvalidate(g_msPort);
                CFRelease(g_msPort);
                g_msPort = NULL;
                return;
            }
            if (errEn == 0) {
                g_cursorEnabled = true;
            }
        }
    }

    MSMouseEvent ev;
    ev.x = dx;
    ev.y = dy;
    ev.buttons = buttons;
    ev.absolute = 0;
    ev.pad[0] = ev.pad[1] = ev.pad[2] = 0;

    CFDataRef evData = CFDataCreate(kCFAllocatorDefault, (const uint8_t *)&ev, sizeof(ev));
    if (evData) {
        /* Use non-stalling 5ms timeout; NEVER invalidate on -1 (SendTimeout during UI animations),
           ONLY invalidate on -3/-4 (dead port after SpringBoard restart) to evict CF remote port cache! */
        int32_t errEv = CFMessagePortSendRequest(g_msPort, 0, evData, 0.005, 0.0, NULL, NULL);
        CFRelease(evData);
        if (errEv == -3 || errEv == -4) {
            CFMessagePortInvalidate(g_msPort);
            CFRelease(g_msPort);
            g_msPort = NULL;
            g_cursorEnabled = false;
        }
    }
}

static IOHIDUserDeviceRef (*orig_IOHIDUserDeviceCreate)(CFAllocatorRef, CFDictionaryRef) = NULL;
static IOReturn (*orig_IOHIDUserDeviceHandleReport)(IOHIDUserDeviceRef, const uint8_t *, CFIndex) = NULL;

static IOHIDUserDeviceRef hook_IOHIDUserDeviceCreate(CFAllocatorRef allocator, CFDictionaryRef properties) {
    IOHIDUserDeviceRef dev = orig_IOHIDUserDeviceCreate(allocator, properties);
    if (!dev || !properties) return dev;

    int32_t vid = 0, pid = 0;
    CFStringRef kVid = CFStringCreateWithCString(kCFAllocatorDefault, "VendorID", kCFStringEncodingUTF8);
    CFStringRef kPid = CFStringCreateWithCString(kCFAllocatorDefault, "ProductID", kCFStringEncodingUTF8);
    CFStringRef kDesc = CFStringCreateWithCString(kCFAllocatorDefault, "ReportDescriptor", kCFStringEncodingUTF8);

    CFNumberRef nVid = (CFNumberRef)CFDictionaryGetValue(properties, kVid);
    CFNumberRef nPid = (CFNumberRef)CFDictionaryGetValue(properties, kPid);
    CFDataRef dDesc = (CFDataRef)CFDictionaryGetValue(properties, kDesc);
    if (nVid) CFNumberGetValue(nVid, kCFNumberSInt32Type, &vid);
    if (nPid) CFNumberGetValue(nPid, kCFNumberSInt32Type, &pid);

    bool isMouse = false, hasReportID = false;
    uint8_t mouseReportID = 0;
    if (dDesc) {
        isMouse = parse_mouse_descriptor(CFDataGetBytePtr(dDesc), CFDataGetLength(dDesc), &hasReportID, &mouseReportID);
    }
    if (vid == 0x05ac && (pid == 0x030d || pid == 0x0269)) {
        isMouse = true;
    }

    CFRelease(kVid);
    CFRelease(kPid);
    CFRelease(kDesc);

    if (isMouse) {
        int slot = -1;
        for (int i = 0; i < MAX_TRACKED_HID; i++) {
            if (g_tracked[i].dev == dev) { slot = i; break; }
        }
        if (slot == -1) {
            slot = g_nextMouseSlot;
            g_nextMouseSlot = (g_nextMouseSlot + 1) % MAX_TRACKED_HID;
        }
        g_tracked[slot].dev = dev;
        g_tracked[slot].vendorID = vid;
        g_tracked[slot].productID = pid;
        g_tracked[slot].isMouse = true;
        g_tracked[slot].hasReportID = hasReportID;
        g_tracked[slot].mouseReportID = mouseReportID;
        g_tracked[slot].loggedPackets = 0;
    }

    char buf[160];
    snprintf(buf, sizeof(buf), "[BTServer] IOHIDUserDeviceCreate dev=%p VID=0x%04x PID=0x%04x isMouse=%d hasRID=%d mouseRID=0x%02x",
             dev, vid, pid, isMouse, hasReportID, mouseReportID);
    bt_log(buf);
    return dev;
}

static IOReturn hook_IOHIDUserDeviceHandleReport(IOHIDUserDeviceRef device, const uint8_t *report, CFIndex reportLength) {
    if (device && report && reportLength >= 3) {
        for (int i = 0; i < MAX_TRACKED_HID; i++) {
            if (g_tracked[i].dev == device && g_tracked[i].isMouse) {
                if (g_tracked[i].loggedPackets < 8) {
                    char hex[96];
                    int pos = snprintf(hex, sizeof(hex), "[BTServer] Mouse pkt len=%ld:", (long)reportLength);
                    for (CFIndex b = 0; b < reportLength && b < 14 && pos < 88; b++) {
                        pos += snprintf(hex + pos, sizeof(hex) - pos, " %02x", report[b]);
                    }
                    bt_log(hex);
                    g_tracked[i].loggedPackets++;
                }

                uint32_t buttons = 0;
                int16_t dx = 0, dy = 0;
                bool matched = false;

                /* Apple Magic Mouse 1 (0x05ac:0x030d): Report ID 0x10 (basic 6-byte) or 0x29 (multitouch) */
                if (g_tracked[i].vendorID == 0x05ac && g_tracked[i].productID == 0x030d) {
                    if ((report[0] == 0x10 || report[0] == 0x29) && reportLength >= 6) {
                        buttons = report[1] & 0x03;
                        dx = (int16_t)((uint16_t)report[2] | ((uint16_t)report[3] << 8));
                        dy = (int16_t)((uint16_t)report[4] | ((uint16_t)report[5] << 8));
                        matched = true;
                    } else if (report[0] == 0x02 && reportLength >= 4) {
                        buttons = report[1] & 0x07;
                        dx = (int8_t)report[2];
                        dy = (int8_t)report[3];
                        matched = true;
                    }
                } else if (g_tracked[i].hasReportID) {
                    if (g_tracked[i].mouseReportID == 0 || report[0] == g_tracked[i].mouseReportID) {
                        if (reportLength >= 6) {
                            buttons = report[1] & 0x07;
                            dx = (int16_t)((uint16_t)report[2] | ((uint16_t)report[3] << 8));
                            dy = (int16_t)((uint16_t)report[4] | ((uint16_t)report[5] << 8));
                            matched = true;
                        } else if (reportLength >= 4) {
                            buttons = report[1] & 0x07;
                            dx = (int8_t)report[2];
                            dy = (int8_t)report[3];
                            matched = true;
                        }
                    }
                } else {
                    buttons = report[0] & 0x07;
                    dx = (int8_t)report[1];
                    dy = (int8_t)report[2];
                    matched = true;
                }

                if (matched) {
                    send_to_mousesupport((float)dx, (float)dy, buttons);
                }
                break;
            }
        }
    }
    return orig_IOHIDUserDeviceHandleReport(device, report, reportLength);
}

static void init_btserver_hooks(void) {
    intptr_t slide = -1;
    uint32_t count = _dyld_image_count();
    for (uint32_t i = 0; i < count; i++) {
        const char *name = _dyld_get_image_name(i);
        if (name && strstr(name, "/BTServer")) {
            slide = _dyld_get_image_vmaddr_slide(i);
            break;
        }
    }
    if (slide != -1) {
        /* Verify AppleTV2,1 10B809 BTServer instruction signature at 0x93dfa: 15 f0 40 0f (tst.w r5, #0x40) */
        const uint8_t *check = (const uint8_t *)(slide + 0x00093dfa);
        if (check[0] == 0x15 && check[1] == 0xf0 && check[2] == 0x40 && check[3] == 0x0f) {
            fn_BTDevice_getType = (BTDevice_getType_t)((uintptr_t)(slide + 0x000835dc) | 1);
            fn_BTDevice_getCoD  = (BTDevice_getCoD_t)((uintptr_t)(slide + 0x000836f0) | 1);
            void *target = (void *)((uintptr_t)(slide + 0x00093d98) | 1);
            MSHookFunction(target, (void *)hook_HidService_isServiceSupported, (void **)&orig_HidService_isServiceSupported);
            bt_log("[BTServer] Hooked HidService::isServiceSupported cleanly!");
        } else {
            bt_log("[BTServer] Warning: HidService signature mismatch, skipped internal hook.");
        }
    }
    MSHookFunction((void *)IOHIDUserDeviceCreate, (void *)hook_IOHIDUserDeviceCreate, (void **)&orig_IOHIDUserDeviceCreate);
    MSHookFunction((void *)IOHIDUserDeviceHandleReport, (void *)hook_IOHIDUserDeviceHandleReport, (void **)&orig_IOHIDUserDeviceHandleReport);
}

/* =========================================================================
 * PART 2: AppleTV & iOS 6 Preferences UI hooks (show mice & pair with 0000)
 * ========================================================================= */

static int g_pretendMouseIsKeyboard = 0;
static IMP orig_BluetoothDevice_type = NULL;

static int hook_BluetoothDevice_type(id self, SEL _cmd) {
    int t = ((int (*)(id, SEL))orig_BluetoothDevice_type)(self, _cmd);
    if (t == 0x19 && g_pretendMouseIsKeyboard > 0) {
        return 0x18; /* Pretend mouse (25) is keyboard (24) for AppleTV Settings UI list filter */
    }
    return t;
}

static IMP orig_SBC_addAvailable = NULL;
static void hook_SBC_addAvailable(id self, SEL _cmd, id device, char forceReload) {
    g_pretendMouseIsKeyboard++;
    ((void (*)(id, SEL, id, char))orig_SBC_addAvailable)(self, _cmd, device, forceReload);
    g_pretendMouseIsKeyboard--;
}

static IMP orig_SBC_productName = NULL;
static id hook_SBC_productName(id self, SEL _cmd, id device, char isForTitle) {
    int realType = ((int (*)(id, SEL))orig_BluetoothDevice_type)(device, sel_registerName("type"));
    if (realType == 0x19) {
        id name = ((id (*)(id, SEL))objc_msgSend)(device, sel_registerName("name"));
        if (name) return name;
    }
    return ((id (*)(id, SEL, id, char))orig_SBC_productName)(self, _cmd, device, isForTitle);
}

static IMP orig_SBC_pairingAction = NULL;
static id hook_SBC_pairingAction(id self, SEL _cmd, id device) {
    g_pretendMouseIsKeyboard++;
    id res = ((id (*)(id, SEL, id))orig_SBC_pairingAction)(self, _cmd, device);
    g_pretendMouseIsKeyboard--;
    return res;
}

static IMP orig_SBC_generatedPinPair = NULL;
static void hook_SBC_generatedPinPair(id self, SEL _cmd, id device) {
    int realType = orig_BluetoothDevice_type
        ? ((int (*)(id, SEL))orig_BluetoothDevice_type)(device, sel_registerName("type"))
        : ((int (*)(id, SEL))objc_msgSend)(device, sel_registerName("type"));
    if (realType == 0x19) {
        /* Mice have no keys to enter a random 4-digit PIN; send standard "0000" PIN automatically! */
        CFStringRef pin = CFStringCreateWithCString(kCFAllocatorDefault, "0000", kCFStringEncodingUTF8);
        ((void (*)(id, SEL, id))objc_msgSend)(device, sel_registerName("setPIN:"), (id)pin);
        CFRelease(pin);
        bt_log("[UI] Auto-supplied PIN 0000 for Bluetooth Mouse pairing!");
        return;
    }
    ((void (*)(id, SEL, id))orig_SBC_generatedPinPair)(self, _cmd, device);
}

static void init_ui_hooks(void) {
    Class clsBTDev = objc_getClass("BluetoothDevice");
    if (clsBTDev) {
        MSHookMessageEx(clsBTDev, sel_registerName("type"), (IMP)hook_BluetoothDevice_type, &orig_BluetoothDevice_type);
    }
    Class clsSBC = objc_getClass("SettingsBluetoothController");
    if (clsSBC) {
        MSHookMessageEx(clsSBC, sel_registerName("_addToAvailableDevicesIfNecessary:forceReload:"),
                        (IMP)hook_SBC_addAvailable, &orig_SBC_addAvailable);
        MSHookMessageEx(clsSBC, sel_registerName("_deviceProductName:isForTitle:"),
                        (IMP)hook_SBC_productName, &orig_SBC_productName);
        MSHookMessageEx(clsSBC, sel_registerName("_devicePairingAction:"),
                        (IMP)hook_SBC_pairingAction, &orig_SBC_pairingAction);
        MSHookMessageEx(clsSBC, sel_registerName("_generatedPinPairWithDevice:"),
                        (IMP)hook_SBC_generatedPinPair, &orig_SBC_generatedPinPair);
        bt_log("[AppleTV] Hooked SettingsBluetoothController for Mouse discovery & PIN 0000!");
    }
}

/* =========================================================================
 * PART 3: AppleTV 5.3 iOS6.appliance loader + custom icon + switch trigger
 * ========================================================================= */

extern Class objc_allocateClassPair(Class superclass, const char *name, size_t extraBytes);
extern void objc_registerClassPair(Class cls);
extern bool class_addMethod(Class cls, SEL name, IMP imp, const char *types);
extern int fork(void);
extern int setsid(void);
extern int execl(const char *path, const char *arg, ...);
extern void _exit(int status);

static void trigger_switch_to_ios6(void) {
    bt_log("[AppleTV] Launching ios4atv-switch ios6!");
    int pid = fork();
    if (pid == 0) {
        setsid();
        execl("/usr/local/bin/ios4atv-switch", "ios4atv-switch", "ios6", (char *)NULL);
        _exit(1);
    }
}

static id ios6app_controllerForIdentifier_args(id self, SEL _cmd, id ident, id args) {
    (void)self; (void)_cmd; (void)ident; (void)args;
    trigger_switch_to_ios6();
    return NULL;
}

static char ios6app_handlePlay(id self, SEL _cmd, id ident, id userInfo) {
    (void)self; (void)_cmd; (void)ident; (void)userInfo;
    trigger_switch_to_ios6();
    return 1;
}

static id ios6app_topShelfController(id self, SEL _cmd) {
    (void)self; (void)_cmd;
    return NULL;
}

static void register_ios6_appliance_class(void) {
    if (objc_getClass("iOS6Appliance")) return;
    Class superCls = objc_getClass("BRBaseAppliance");
    if (!superCls) return;
    Class cls = objc_allocateClassPair(superCls, "iOS6Appliance", 0);
    if (!cls) return;
    class_addMethod(cls, sel_registerName("controllerForIdentifier:args:"), (IMP)ios6app_controllerForIdentifier_args, "@@:@@");
    class_addMethod(cls, sel_registerName("handlePlay:userInfo:"), (IMP)ios6app_handlePlay, "c@:@@");
    class_addMethod(cls, sel_registerName("topShelfController"), (IMP)ios6app_topShelfController, "@@:");
    objc_registerClassPair(cls);
    bt_log("[AppleTV] Registered iOS6Appliance subclass of BRBaseAppliance.");
}

static IMP orig_BRAM_loadApplianceAtPath = NULL;
static id hook_BRAM_loadApplianceAtPath(id self, SEL _cmd, id path) {
    if (path) {
        const char *cpath = ((const char *(*)(id, SEL))objc_msgSend)(path, sel_registerName("UTF8String"));
        if (cpath && strstr(cpath, "iOS6.appliance")) {
            register_ios6_appliance_class();
            Class clsDict = objc_getClass("NSDictionary");
            Class clsInfo = objc_getClass("BRApplianceInfo");
            Class clsApp = objc_getClass("iOS6Appliance");
            if (clsDict && clsInfo && clsApp) {
                id desc = ((id (*)(id, SEL, id))objc_msgSend)((id)clsDict, sel_registerName("dictionaryWithContentsOfFile:"), path);
                id info = desc ? ((id (*)(id, SEL, id))objc_msgSend)((id)clsInfo, sel_registerName("infoForApplianceDescription:"), desc) : NULL;
                if (info) {
                    id inst = ((id (*)(id, SEL))objc_msgSend)((id)clsApp, sel_registerName("alloc"));
                    inst = ((id (*)(id, SEL, id))objc_msgSend)(inst, sel_registerName("initWithApplianceInfo:"), info);
                    bt_log("[AppleTV] Loaded iOS6.appliance bypassing 5-class whitelist!");
                    return inst;
                }
            }
        }
    }
    return ((id (*)(id, SEL, id))orig_BRAM_loadApplianceAtPath)(self, _cmd, path);
}

static IMP orig_MMC_imageForAppliance = NULL;
static id hook_MMC_imageForAppliance(id self, SEL _cmd, id appliance) {
    if (appliance) {
        id info = ((id (*)(id, SEL))objc_msgSend)(appliance, sel_registerName("applianceInfo"));
        id key = info ? ((id (*)(id, SEL))objc_msgSend)(info, sel_registerName("key")) : NULL;
        const char *ckey = key ? ((const char *(*)(id, SEL))objc_msgSend)(key, sel_registerName("UTF8String")) : NULL;
        if (ckey && strcmp(ckey, "com.apple.frontrow.appliance.ios6") == 0) {
            Class clsImg = objc_getClass("BRImage");
            Class clsStr = objc_getClass("NSString");
            if (clsImg && clsStr) {
                id p = ((id (*)(id, SEL, const char *))objc_msgSend)((id)clsStr, sel_registerName("stringWithUTF8String:"),
                       "/Applications/AppleTV.app/com.apple.frontrow.appliance.ios6@720.png");
                id img = ((id (*)(id, SEL, id))objc_msgSend)((id)clsImg, sel_registerName("imageWithPath:"), p);
                if (img) return img;
            }
        }
    }
    return ((id (*)(id, SEL, id))orig_MMC_imageForAppliance)(self, _cmd, appliance);
}

static IMP orig_MMC_pushController = NULL;
static void hook_MMC_pushController(id self, SEL _cmd, id obj) {
    if (obj && ((char (*)(id, SEL, SEL))objc_msgSend)(obj, sel_registerName("respondsToSelector:"), sel_registerName("applianceInfo"))) {
        id info = ((id (*)(id, SEL))objc_msgSend)(obj, sel_registerName("applianceInfo"));
        id key = info ? ((id (*)(id, SEL))objc_msgSend)(info, sel_registerName("key")) : NULL;
        const char *ckey = key ? ((const char *(*)(id, SEL))objc_msgSend)(key, sel_registerName("UTF8String")) : NULL;
        if (ckey && strcmp(ckey, "com.apple.frontrow.appliance.ios6") == 0) {
            trigger_switch_to_ios6();
            return;
        }
    }
    ((void (*)(id, SEL, id))orig_MMC_pushController)(self, _cmd, obj);
}

static IMP orig_BRAM_controllerForKey = NULL;
static id hook_BRAM_controllerForKey(id self, SEL _cmd, id key, id ident, id args) {
    if (key) {
        const char *ckey = ((const char *(*)(id, SEL))objc_msgSend)(key, sel_registerName("UTF8String"));
        if (ckey && strcmp(ckey, "com.apple.frontrow.appliance.ios6") == 0) {
            trigger_switch_to_ios6();
            return NULL;
        }
    }
    return ((id (*)(id, SEL, id, id, id))orig_BRAM_controllerForKey)(self, _cmd, key, ident, args);
}

static void init_ios6_appliance_hooks(void) {
    register_ios6_appliance_class();
    Class clsMgr = objc_getClass("BRApplianceManager");
    if (clsMgr) {
        MSHookMessageEx(clsMgr, sel_registerName("_loadApplianceAtPath:"),
                        (IMP)hook_BRAM_loadApplianceAtPath, &orig_BRAM_loadApplianceAtPath);
        MSHookMessageEx(clsMgr, sel_registerName("controllerForApplianceKey:identifier:args:"),
                        (IMP)hook_BRAM_controllerForKey, &orig_BRAM_controllerForKey);
    }
    Class clsMMC = objc_getClass("ATVMainMenuController");
    if (clsMMC) {
        MSHookMessageEx(clsMMC, sel_registerName("_imageForAppliance:"),
                        (IMP)hook_MMC_imageForAppliance, &orig_MMC_imageForAppliance);
        MSHookMessageEx(clsMMC, sel_registerName("_pushControllerForApplianceOrMerchant:"),
                        (IMP)hook_MMC_pushController, &orig_MMC_pushController);
    }
    bt_log("[AppleTV] Hooked BRApplianceManager + ATVMainMenuController for iOS 6 tile!");
}

__attribute__((constructor))
static void btmouse_init(void) {
    const char *prog = getprogname();
    if (!prog) return;
    if (strcmp(prog, "BTServer") == 0) {
        init_btserver_hooks();
    } else if (strcmp(prog, "AppleTV") == 0) {
        init_ui_hooks();
        init_ios6_appliance_hooks();
    } else if (strcmp(prog, "Preferences") == 0) {
        init_ui_hooks();
    }
}
