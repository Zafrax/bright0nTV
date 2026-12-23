#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

static void run_sh(const char *cmd) {
    pid_t pid = fork();
    if (pid == 0) {
        execl("/bin/sh", "sh", "-c", cmd, NULL);
        _exit(127);
    } else if (pid > 0) {
        int status = 0;
        waitpid(pid, &status, 0);
    }
}

static void log_msg(const char *msg) {
    printf("%s\n", msg);
    FILE *f = fopen("/private/var/ios6/switch.log", "a");
    if (f) {
        fprintf(f, "%s\n", msg);
        fclose(f);
    }
}

static void detach_if_needed(bool fg) {
    if (fg) return;
    pid_t pid = fork();
    if (pid < 0) return;
    if (pid > 0) {
        _exit(0);
    }
    setsid();
}

/* iOS4aTV.dylib reads the request when SpringBoard starts, and logs what the TV offers and what it chose. */
#define DISPLAY_REQUEST_PATH "/var/mobile/Library/Preferences/com.ios4atv.display"
#define DISPLAY_PROBE_PATH   "/var/mobile/Library/Preferences/com.ios4atv.display.probe"
/* iOS4aTV.dylib in the next backboardd finds this, removes it and shows our logo until the new screen draws. */
#define SWITCHING_MARKER "/var/mobile/Library/Preferences/com.ios4atv.switching"
#define MOBILE_UID 501

static bool write_for_mobile(const char *path, const char *text) {
    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "%s\n", text);
    fclose(f);
    chmod(path, 0644);
    chown(path, MOBILE_UID, MOBILE_UID);
    return true;
}

static int display_command(const char *what) {
    if (strcmp(what, "status") == 0) {
        run_sh("grep -E '\\] (Display|Probe):' /var/mobile/Library/Preferences/ios4atv_debug.log | tail -n 400");
        return 0;
    }
    if (strcmp(what, "probe") == 0) {
        if (!write_for_mobile(DISPLAY_PROBE_PATH, "1")) return 2;
        log_msg("[display] Display details will be logged at the next switch into iOS 6.");
        return 0;
    }
    if (strcmp(what, "try") == 0 || strcmp(what, "keep") == 0) {
        if (!write_for_mobile(DISPLAY_REQUEST_PATH, what)) return 2;
    } else if (strcmp(what, "720p") == 0) {
        unlink(DISPLAY_REQUEST_PATH);
    } else {
        printf("Usage: ios4atv-switch display <try|keep|720p|status|probe>\n");
        return 1;
    }
    /* Only SpringBoard: restarting backboardd with it can leave a black screen */
    if (access("/var/mobile/Library/Preferences/com.ios4atv.active", F_OK) == 0) {
        run_sh("/usr/bin/killall -9 SpringBoard >/dev/null 2>&1");
        log_msg("[display] Restarting the Home Screen to apply the change.");
    } else {
        log_msg("[display] Saved. It applies at the next switch into iOS 6.");
    }
    return 0;
}

int main(int argc, char **argv) {
    setuid(0);
    setgid(0);

    if (argc < 2) {
        printf("Usage: %s <ios6|tvos|reset-setup|status|display> [--fg]\n", argv[0]);
        return 1;
    }

    bool fg = false;
    if (argc >= 3 && (strcmp(argv[2], "--fg") == 0 || strcmp(argv[2], "--no-reboot") == 0)) {
        fg = true;
    }

    if (strcmp(argv[1], "status") == 0) {
        if (access("/var/mobile/Library/Preferences/com.ios4atv.active", F_OK) == 0) {
            puts("ios6");
        } else {
            puts("tvos");
        }
        return 0;
    }

    if (strcmp(argv[1], "reset-setup") == 0) {
        unlink("/var/mobile/Library/Preferences/com.apple.purplebuddy.plist");
        log_msg("[switch] Reset com.apple.purplebuddy.plist so Setup.app runs.");
        return 0;
    }

    if (strcmp(argv[1], "display") == 0) {
        return display_command(argc >= 3 ? argv[2] : "");
    }

    if (strcmp(argv[1], "ios6") == 0) {
        if (access("/private/var/ios6/caches/ipad_cache/dyld_shared_cache_armv7", R_OK) != 0 ||
            access("/private/var/ios6/Applications_ios6", R_OK) != 0 ||
            access("/private/var/ios6/daemons_live/com.apple.SpringBoard.plist", R_OK) != 0 ||
            access("/System/Library/CoreServices/SpringBoard.app/SpringBoard", R_OK) != 0) {
            log_msg("[switch] ERROR: Missing iOS 6 live switch prerequisites under /private/var/ios6!");
            return 2;
        }

        detach_if_needed(fg);
        log_msg("[switch] Live-switching Apple TV 2 -> Stock iOS 6 (no reboot, 10B809 root preserved)...");

        /* 1. Mark iOS 6 mode active in Preferences (Seatbelt-readable by all apps!) */
        FILE *m = fopen("/var/mobile/Library/Preferences/com.ios4atv.active", "w");
        if (m) { fprintf(m, "1\n"); fclose(m); }
        chmod("/var/mobile/Library/Preferences/com.ios4atv.active", 0644);

        /* 2. Unload AppleTV.app (FrontRow) & CommCenterLite (cellular XPC stub that deadlocks CoreTelephony) */
        run_sh("/bin/launchctl unload /System/Library/LaunchDaemons/com.apple.frontrow.plist >/dev/null 2>&1");
        run_sh("/bin/launchctl unload /System/Library/LaunchDaemons/com.apple.CommCenterLite.plist >/dev/null 2>&1");
        run_sh("/bin/launchctl remove com.apple.CommCenter >/dev/null 2>&1");

        /* 3. Park real /Applications on / -> /Applications_atv_parked, symlink iOS 6 apps */
        struct stat st;
        if (lstat("/Applications", &st) == 0) {
            if (S_ISLNK(st.st_mode)) {
                unlink("/Applications");
            } else if (S_ISDIR(st.st_mode)) {
                rename("/Applications", "/Applications_atv_parked");
            }
        }
        symlink("/private/var/ios6/Applications_ios6", "/Applications");

        /* 4. Park real /System/Library/Fonts on / -> Fonts_atv_parked, symlink iOS 6 fonts */
        if (lstat("/System/Library/Fonts", &st) == 0) {
            if (S_ISLNK(st.st_mode)) {
                unlink("/System/Library/Fonts");
            } else if (S_ISDIR(st.st_mode)) {
                rename("/System/Library/Fonts", "/System/Library/Fonts_atv_parked");
            }
        }
        symlink("/private/var/ios6/System_Fonts", "/System/Library/Fonts");

        /* 5. Clear LaunchServices cache so lsd indexes iOS 6 /Applications */
        unlink("/var/mobile/Library/Caches/com.apple.LaunchServices-045.csstore");
        sync();

        /* 6. Ensure NO global DYLD_* env pollutes sshd or system daemons! */
        run_sh("/bin/launchctl unsetenv DYLD_INSERT_LIBRARIES >/dev/null 2>&1");
        run_sh("/bin/launchctl unsetenv DYLD_SHARED_REGION >/dev/null 2>&1");
        run_sh("/bin/launchctl unsetenv DYLD_SHARED_CACHE_DIR >/dev/null 2>&1");
        run_sh("/bin/launchctl unsetenv DYLD_SHARED_CACHE_DONT_VALIDATE >/dev/null 2>&1");

        /* 7. Load essential iOS 6 daemons + SpringBoard in memory */
        run_sh("/bin/launchctl load /private/var/ios6/daemons_live/*.plist >/dev/null 2>&1");

        /* 8. Restart backboardd & lsd so backboardd launches SpringBoard immediately */
        write_for_mobile(SWITCHING_MARKER, "ios6");
        run_sh("/usr/bin/killall -9 AppleTV lsd backboardd >/dev/null 2>&1");
        log_msg("[switch] Live switch to Stock iOS 6 complete!");
        return 0;
    }

    if (strcmp(argv[1], "tvos") == 0) {
        detach_if_needed(fg);
        log_msg("[switch] Live-switching Apple TV 2 -> Apple TV Software 5.3 (no reboot)...");

        /* 1. Clear active flag FIRST so iOS4aTV.dylib goes dormant */
        unlink("/var/mobile/Library/Preferences/com.ios4atv.active");
        unlink("/private/var/ios6/active_ios6");

        /* 2. Unset private iPad dyld cache env & unload SpringBoard + iOS 6 daemons in memory */
        run_sh("/bin/launchctl unsetenv DYLD_SHARED_REGION >/dev/null 2>&1");
        run_sh("/bin/launchctl unsetenv DYLD_SHARED_CACHE_DIR >/dev/null 2>&1");
        run_sh("/bin/launchctl unsetenv DYLD_SHARED_CACHE_DONT_VALIDATE >/dev/null 2>&1");
        run_sh("/bin/launchctl unload /private/var/ios6/daemons_live/*.plist >/dev/null 2>&1");

        /* 3. Restore real /Applications directory on / */
        struct stat st;
        if (lstat("/Applications", &st) == 0 && S_ISLNK(st.st_mode)) {
            unlink("/Applications");
        }
        if (access("/Applications_atv_parked", F_OK) == 0 &&
            access("/Applications", F_OK) != 0) {
            rename("/Applications_atv_parked", "/Applications");
        }

        /* 4. Restore real /System/Library/Fonts directory on / */
        if (lstat("/System/Library/Fonts", &st) == 0 && S_ISLNK(st.st_mode)) {
            unlink("/System/Library/Fonts");
        }
        if (access("/System/Library/Fonts_atv_parked", F_OK) == 0 &&
            access("/System/Library/Fonts", F_OK) != 0) {
            rename("/System/Library/Fonts_atv_parked", "/System/Library/Fonts");
        }

        /* 5. Clear LaunchServices cache and load FrontRow */
        unlink("/var/mobile/Library/Caches/com.apple.LaunchServices-045.csstore");
        sync();

        run_sh("/bin/launchctl load /System/Library/LaunchDaemons/com.apple.frontrow.plist >/dev/null 2>&1");
        write_for_mobile(SWITCHING_MARKER, "tvos");
        run_sh("/usr/bin/killall -9 SpringBoard Setup SwitchToTV lsd backboardd >/dev/null 2>&1");
        log_msg("[switch] Live switch to Apple TV 5.3 complete!");
        return 0;
    }

    printf("Unknown command: %s\n", argv[1]);
    return 1;
}
