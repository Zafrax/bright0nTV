#include <stdint.h>

typedef const void *CFTypeRef;
typedef const struct __CFAllocator *CFAllocatorRef;
typedef const struct __CFString *CFStringRef;
typedef struct __CFMessagePort *CFMessagePortRef;

extern CFMessagePortRef CFMessagePortCreateRemote(CFAllocatorRef allocator, CFStringRef name);
extern CFMessagePortRef CFMessagePortCreateLocal(CFAllocatorRef allocator, CFStringRef name,
                                                 void *callout, void *context, uint8_t *shouldFreeInfo);

CFMessagePortRef rocketbootstrap_cfmessageportcreateremote(CFAllocatorRef allocator, CFStringRef name) {
    return CFMessagePortCreateRemote(allocator, name);
}

CFMessagePortRef rocketbootstrap_cfmessageportcreatelocal(CFAllocatorRef allocator, CFStringRef name,
                                                          void *callout, void *context, uint8_t *shouldFreeInfo) {
    return CFMessagePortCreateLocal(allocator, name, callout, context, shouldFreeInfo);
}

void rocketbootstrap_cfmessageportexposelocal(CFMessagePortRef port) {
    (void)port;
}

int32_t rocketbootstrap_unlock(const char *name) {
    (void)name;
    return 0;
}

int32_t rocketbootstrap_look_up(uint32_t bp, const char *name, uint32_t *sp) {
    extern void *dlsym(void *handle, const char *symbol);
    int32_t (*fn)(uint32_t, const char *, uint32_t *) = (int32_t (*)(uint32_t, const char *, uint32_t *))dlsym((void *)(intptr_t)(-2), "bootstrap_look_up");
    return fn ? fn(bp, name, sp) : 1102;
}
