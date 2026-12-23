/* RocketBootstrap for the Apple TV. MouseSupport needs it.
 *
 * On iOS 6 the real RocketBootstrap passes every call straight to the system, so this file does the same. It has every
 * function of the real library's public header, so other tweaks that use RocketBootstrap work with it too.
 * scripts/install_on_atv.sh keeps packages from replacing or removing it. */
#include <stdint.h>

typedef const struct __CFAllocator *CFAllocatorRef;
typedef const struct __CFString *CFStringRef;
typedef struct __CFMessagePort *CFMessagePortRef;

extern void *dlsym(void *handle, const char *symbol);
extern CFMessagePortRef CFMessagePortCreateRemote(CFAllocatorRef allocator, CFStringRef name);
extern CFMessagePortRef CFMessagePortCreateLocal(CFAllocatorRef allocator, CFStringRef name,
                                                 void *callout, void *context, uint8_t *shouldFreeInfo);

#define BOOTSTRAP_UNKNOWN_SERVICE 1102

static void *system_function(const char *name) {
    return dlsym((void *)(intptr_t)(-2) /* RTLD_DEFAULT */, name);
}

CFMessagePortRef rocketbootstrap_cfmessageportcreateremote(CFAllocatorRef allocator, CFStringRef name) {
    return CFMessagePortCreateRemote(allocator, name);
}

CFMessagePortRef rocketbootstrap_cfmessageportcreatelocal(CFAllocatorRef allocator, CFStringRef name,
                                                          void *callout, void *context, uint8_t *shouldFreeInfo) {
    return CFMessagePortCreateLocal(allocator, name, callout, context, shouldFreeInfo);
}

int32_t rocketbootstrap_cfmessageportexposelocal(CFMessagePortRef port) {
    (void)port;
    return 0;
}

void rocketbootstrap_distributedmessagingcenter_apply(void *messagingCenter) {
    (void)messagingCenter;
}

int32_t rocketbootstrap_unlock(const char *name) {
    (void)name;
    return 0;
}

int32_t _rocketbootstrap_is_unlocked(const char *name) {
    (void)name;
    return 1;
}

int32_t rocketbootstrap_look_up(uint32_t bp, const char *name, uint32_t *sp) {
    int32_t (*fn)(uint32_t, const char *, uint32_t *) =
        (int32_t (*)(uint32_t, const char *, uint32_t *))system_function("bootstrap_look_up");
    return fn ? fn(bp, name, sp) : BOOTSTRAP_UNKNOWN_SERVICE;
}

int32_t rocketbootstrap_register(uint32_t bp, char *name, uint32_t sp) {
    int32_t (*fn)(uint32_t, char *, uint32_t) =
        (int32_t (*)(uint32_t, char *, uint32_t))system_function("bootstrap_register");
    return fn ? fn(bp, name, sp) : BOOTSTRAP_UNKNOWN_SERVICE;
}

/* The same steps as the real library: register or look up the name, then make the connection from its port. */
void *rocketbootstrap_xpc_connection_create(const char *name, void *targetq, uint64_t flags) {
    void *(*create)(const char *, void *) = (void *(*)(const char *, void *))system_function("xpc_connection_create");
    void (*release)(void *) = (void (*)(void *))system_function("xpc_release");
    uint32_t *bootstrap = (uint32_t *)system_function("bootstrap_port");
    if (!create || !release || !bootstrap) return 0;

    if (flags & 1 /* XPC_CONNECTION_MACH_SERVICE_LISTENER */) {
        uint32_t (*listenerPort)(void *) = (uint32_t (*)(void *))system_function("_xpc_connection_copy_listener_port");
        void *listener = listenerPort ? create(0, targetq) : 0;
        if (listener && rocketbootstrap_register(*bootstrap, (char *)name, listenerPort(listener)) != 0) {
            release(listener);
            return 0;
        }
        return listener;
    }

    void *(*endpointCreate)(uint32_t) = (void *(*)(uint32_t))system_function("_xpc_endpoint_create");
    void *(*fromEndpoint)(void *) = (void *(*)(void *))system_function("xpc_connection_create_from_endpoint");
    void (*setQueue)(void *, void *) = (void (*)(void *, void *))system_function("xpc_connection_set_target_queue");
    uint32_t port = 0;
    if (!endpointCreate || !fromEndpoint || rocketbootstrap_look_up(*bootstrap, name, &port) != 0) return 0;
    void *endpoint = endpointCreate(port);
    if (!endpoint) return 0;
    void *connection = fromEndpoint(endpoint);
    release(endpoint);
    if (connection && targetq && setQueue) setQueue(connection, targetq);
    return connection;
}

/* iOS 6 has no team identifiers to take off, so this is the entitlement as it is. */
void *rocketbootstrap_xpc_connection_copy_application_identifier(void *connection) {
    void *(*copyValue)(void *, const char *) =
        (void *(*)(void *, const char *))system_function("xpc_connection_copy_entitlement_value");
    return copyValue ? copyValue(connection, "application-identifier") : 0;
}
