#!/bin/bash
#
# bright0nTV One-Command Installer for Jailbroken Apple TV 2nd Gen (AppleTV2,1 / 5.3 / 10B809)
#
# Usage:
#   ./install.sh <apple-tv-ip-or-hostname> [options]
#
# Options:
#   --ipsw <path>     Path to iPad2,1_6.1.3_10B329_Restore.ipsw (default: ./iPad2,1_6.1.3_10B329_Restore.ipsw)
#   --key <path>      SSH private key to authenticate as root (optional; password prompt if omitted)
#   --skip-build      Skip recompiling tweaks/binaries in build/
#   --with-cydia      Also install/upgrade native iOS 6 Cydia 1.1.30 onto the iOS 6 Home Screen
#   --no-melder       Don't put the Melder package manager on the iOS 6 Home Screen
#
set -euo pipefail
export COPYFILE_DISABLE=1

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD="$ROOT/build"
TWEAKS="$ROOT/tweaks"
DONOR="$ROOT/donor"
DONOR_MNT="$DONOR/mnt"
STUBS="$TWEAKS/stubs"
SUBSTRATE="$ROOT/device_bins/CydiaSubstrate"

ATV_HOST=""
IPSW="$ROOT/iPad2,1_6.1.3_10B329_Restore.ipsw"
SSH_KEY=""
SKIP_BUILD=0
WITH_CYDIA=0
WITH_MELDER=1

while [ $# -gt 0 ]; do
    case "$1" in
        --ipsw)       IPSW="$2"; shift 2 ;;
        --key)        SSH_KEY="$2"; shift 2 ;;
        --skip-build) SKIP_BUILD=1; shift ;;
        --with-cydia) WITH_CYDIA=1; shift ;;
        --no-melder)  WITH_MELDER=0; shift ;;
        -h|--help)
            sed -n '3,14p' "$0" | sed 's/^# \{0,1\}//'
            exit 0
            ;;
        -*)
            echo "Unknown option: $1" >&2
            exit 1
            ;;
        *)
            if [ -z "$ATV_HOST" ]; then
                ATV_HOST="$1"
            else
                echo "Unexpected argument: $1" >&2
                exit 1
            fi
            shift
            ;;
    esac
done

if [ -z "$ATV_HOST" ]; then
    echo "Usage: $0 <apple-tv-ip-or-hostname> [--ipsw path] [--key path] [--skip-build] [--with-cydia] [--no-melder]" >&2
    exit 1
fi

# Auto-use repo SSH key if present and no --key was supplied
if [ -z "$SSH_KEY" ] && [ -f "$ROOT/keys/atv_ed25519" ]; then
    SSH_KEY="$ROOT/keys/atv_ed25519"
fi

# Legacy OpenSSH compatibility flags required by iOS 6 / Apple TV 5.3 OpenSSH
CTRL_SOCK="/tmp/ios4atv_ssh_$$.sock"
SSH_OPTS=(
    -o StrictHostKeyChecking=no
    -o UserKnownHostsFile=/dev/null
    -o HostKeyAlgorithms=+ssh-rsa
    -o PubkeyAcceptedAlgorithms=+ssh-rsa,ssh-ed25519
    -o KexAlgorithms=+diffie-hellman-group14-sha1,diffie-hellman-group1-sha1,diffie-hellman-group-exchange-sha1
    -o Ciphers=+aes128-cbc,3des-cbc,aes256-cbc,aes128-ctr,aes256-ctr
    -o ConnectTimeout=20
    -o ControlMaster=auto
    -o "ControlPath=$CTRL_SOCK"
    -o ControlPersist=300
)
if [ -n "$SSH_KEY" ]; then
    SSH_OPTS+=(-i "$SSH_KEY" -o IdentitiesOnly=yes)
fi

cleanup() {
    ssh "${SSH_OPTS[@]}" -O exit "root@$ATV_HOST" >/dev/null 2>&1 || true
    rm -f "$CTRL_SOCK"
}
trap cleanup EXIT

atv_ssh() {
    ssh "${SSH_OPTS[@]}" "root@$ATV_HOST" "$@"
}

atv_scp() {
    scp -O "${SSH_OPTS[@]}" "$@"
}

echo "================================================================"
echo "  bright0nTV Installer -> root@$ATV_HOST"
echo "================================================================"

# ------------------------------------------------------------------
# Step 1: Verify Apple TV SSH connectivity & hardware/OS version
# ------------------------------------------------------------------
echo "[1/6] Connecting to Apple TV ($ATV_HOST)..."
HW_INFO="$(atv_ssh 'uname -m; sw_vers -productVersion 2>/dev/null || true; sw_vers -buildVersion 2>/dev/null || true')"
echo "$HW_INFO" | sed 's/^/  /'
if ! echo "$HW_INFO" | grep -q "AppleTV2,1"; then
    echo "ERROR: Target device does not report AppleTV2,1! Aborting for safety." >&2
    exit 1
fi

# Ensure Apple TV is in tvOS mode before installing
atv_ssh 'if [ -f /var/mobile/Library/Preferences/com.ios4atv.active ] && [ -x /usr/local/bin/ios4atv-switch ]; then
    echo "  Currently in iOS 6 mode; switching back to Apple TV 5.3 before installing..."
    /usr/local/bin/ios4atv-switch tvos --fg || true
    sleep 3
fi'

# Check required packages on Apple TV
echo "  Checking required packages (mobilesubstrate, ldid, mousesupport, hidsupport, preferenceloader)..."
atv_ssh '
MISSING=""
for pkg in mobilesubstrate ldid jp.ashikase.mousesupport preferenceloader; do
    if ! dpkg -s "$pkg" >/dev/null 2>&1; then
        MISSING="$MISSING $pkg"
    fi
done
# The Cydia package runs the check that puts Apple TV mode back after a power cut. Its app stays off the iOS 6 Home Screen.
if [ ! -f /usr/libexec/cydia/startup ]; then
    MISSING="$MISSING cydia"
fi
if [ -n "$MISSING" ]; then
    echo "  Installing missing packages:$MISSING"
    apt-get update >/dev/null 2>&1 || true
    DEBIAN_FRONTEND=noninteractive apt-get install -y --force-yes $MISSING || true
fi
if ! which ldid >/dev/null 2>&1; then
    echo "ERROR: ldid is required on the Apple TV. Install Link Identity Editor (ldid) from Melder or Cydia." >&2
    exit 1
fi
if [ ! -f /usr/libexec/cydia/startup ]; then
    echo "ERROR: the cydia package is required on the Apple TV, to bring back Apple TV mode after a power cut." >&2
    exit 1
fi
'

# ------------------------------------------------------------------
# Step 2: Mount iPad2,1 6.1.3 (10B329) donor rootfs
# ------------------------------------------------------------------
echo "[2/6] Preparing iPad2,1 6.1.3 (10B329) donor rootfs..."
if [ ! -d "$DONOR_MNT/System/Library/CoreServices/SpringBoard.app" ]; then
    if [ ! -f "$DONOR/rootfs_dec.dmg" ]; then
        if [ ! -f "$IPSW" ]; then
            echo "ERROR: Donor IPSW not found at: $IPSW" >&2
            echo "Download iPad2,1_6.1.3_10B329_Restore.ipsw and place it in $ROOT or pass --ipsw <path>." >&2
            exit 1
        fi
        mkdir -p "$DONOR"
        echo "  Extracting 048-2634-005.dmg from $IPSW..."
        unzip -o -j "$IPSW" "048-2634-005.dmg" -d "$DONOR"
        ROOTFS_KEY="70f5ac054bf50a522fd39071f6acbd92954804599c1507b881d7d9c4026005e3867bfab0"
        echo "  Decrypting rootfs DMG..."
        "$ROOT/scripts/bin/dmg" extract "$DONOR/048-2634-005.dmg" "$DONOR/rootfs_dec.dmg" -k "$ROOTFS_KEY"
        rm -f "$DONOR/048-2634-005.dmg"
    fi
    mkdir -p "$DONOR_MNT"
    echo "  Mounting $DONOR/rootfs_dec.dmg at $DONOR_MNT..."
    hdiutil attach "$DONOR/rootfs_dec.dmg" -mountpoint "$DONOR_MNT" -readonly -nobrowse >/dev/null
fi
echo "  Donor rootfs ready at $DONOR_MNT."

# ------------------------------------------------------------------
# Step 3: Build armv7 tweaks & switchers from source
# ------------------------------------------------------------------
if [ "$SKIP_BUILD" -eq 0 ]; then
    echo "[3/6] Compiling armv7 iOS 6 tweaks & switcher binaries..."
    SDK="$(xcrun --sdk macosx --show-sdk-path)"
    CC_FLAGS=(-target armv7-apple-ios6.0 -arch armv7 -mno-thumb -O2 -isysroot "$SDK" -miphoneos-version-min=6.0 -Wno-deprecated-declarations -nostdlib -Wl,-segalign,0x1000)

    clang "${CC_FLAGS[@]}" -dynamiclib \
        -install_name /Library/MobileSubstrate/DynamicLibraries/iOS4aTV.dylib \
        "$TWEAKS/core/iOS4aTV.c" \
        "$STUBS/libSystem.tbd" "$STUBS/CoreFoundation.tbd" "$STUBS/CoreGraphics.tbd" \
        "$STUBS/libobjc.tbd" "$STUBS/libMobileGestalt.tbd" "$STUBS/SystemConfiguration.tbd" \
        "$SUBSTRATE" -o "$BUILD/iOS4aTV.dylib"

    clang "${CC_FLAGS[@]}" -dynamiclib \
        -install_name /Library/MobileSubstrate/DynamicLibraries/BTMouseEnabler.dylib \
        "$TWEAKS/btmouse/BTMouseEnabler.c" \
        "$STUBS/libSystem.tbd" "$STUBS/CoreFoundation.tbd" "$STUBS/IOKit.tbd" \
        "$STUBS/libobjc.tbd" "$SUBSTRATE" -o "$BUILD/BTMouseEnabler.dylib"

    clang "${CC_FLAGS[@]}" -dynamiclib \
        -install_name /usr/lib/librocketbootstrap.dylib \
        "$TWEAKS/btmouse/librocketbootstrap.c" \
        "$STUBS/libSystem.tbd" "$STUBS/CoreFoundation.tbd" \
        -o "$BUILD/librocketbootstrap.dylib"

    clang "${CC_FLAGS[@]}" -Wl,-e,_main \
        "$TWEAKS/switcher_cli/ios4atv_switch.c" \
        "$STUBS/libSystem.tbd" -o "$BUILD/ios4atv-switch"

    clang "${CC_FLAGS[@]}" -Wl,-e,_main \
        "$TWEAKS/switcher_ios/SwitchToTV.c" \
        "$STUBS/libSystem.tbd" "$STUBS/CoreFoundation.tbd" "$STUBS/Foundation.tbd" \
        "$STUBS/UIKit.tbd" "$STUBS/libobjc.tbd" -o "$BUILD/SwitchToTV.app/SwitchToTV"

    echo "  Built iOS4aTV.dylib, BTMouseEnabler.dylib, librocketbootstrap.dylib, ios4atv-switch, and SwitchToTV."
else
    echo "[3/6] Skipping compilation (--skip-build)."
fi

# ------------------------------------------------------------------
# Step 4: Stage iOS 6 payload
# ------------------------------------------------------------------
echo "[4/6] Staging iOS 6 payload..."
STAGE="$BUILD/staging_ios6"
rm -rf "$STAGE"
mkdir -p "$STAGE/caches" \
         "$STAGE/Applications_ios6" \
         "$STAGE/daemons_live" \
         "$STAGE/atv_ld_scoped" \
         "$STAGE/bins" \
         "$STAGE/root_stash/CoreServices" \
         "$STAGE/root_stash/Library" \
         "$STAGE/root_stash/SystemLibrary" \
         "$STAGE/root_stash/usr_libexec" \
         "$STAGE/root_stash/usr_sbin" \
         "$STAGE/tvos_appliance"

cp -a "$DONOR_MNT/System/Library/Caches/com.apple.dyld/dyld_shared_cache_armv7" "$STAGE/caches/ipad_dyld_shared_cache_armv7"

SKIP_APPS="Camera.app|Photo Booth.app|MobilePhone.app|DataActivation.app|FieldTest.app|DemoApp.app|WhatsNew.app"
for app in "$DONOR_MNT/Applications/"*.app; do
    base="$(basename "$app")"
    if echo "$base" | grep -Eq "^($SKIP_APPS)$"; then
        continue
    fi
    cp -a "$app" "$STAGE/Applications_ios6/"
done
cp -a "$BUILD/SwitchToTV.app" "$STAGE/Applications_ios6/"

cp -a "$DONOR_MNT/System/Library/CoreServices/SpringBoard.app" "$STAGE/root_stash/CoreServices/"
cp -a "$BUILD/K66AP.plist" "$STAGE/root_stash/CoreServices/SpringBoard.app/K66AP.plist"
cp -a "$DONOR_MNT/System/Library/CoreServices/AssistiveTouch.app" "$STAGE/root_stash/CoreServices/"
cp -a "$DONOR_MNT/System/Library/CoreServices/VoiceOverTouch.app" "$STAGE/root_stash/CoreServices/"

cp -a "$DONOR_MNT/System/Library/Fonts" "$STAGE/System_Fonts"
cp -a "$DONOR_MNT/System/Library/Frameworks" "$STAGE/root_stash/Frameworks_full"
cp -a "$DONOR_MNT/System/Library/PrivateFrameworks" "$STAGE/root_stash/PrivateFrameworks_full"

for sdir in TextInput LinguisticData PreferenceBundles AccessibilityBundles \
            SpringBoardPlugins WeeAppPlugins BulletinBoardPlugins SetupAssistantBundles \
            KeyboardLayouts SocialServices Accounts DataClassMigrators LocationBundles \
            MediaStreamPlugins SyncBundles UserEventPlugins "Operator Bundles" UsageBundles Audio; do
    [ -e "$DONOR_MNT/System/Library/$sdir" ] && cp -a "$DONOR_MNT/System/Library/$sdir" "$STAGE/root_stash/SystemLibrary/"
done

for ldir in Wallpaper Ringtones Audio; do
    [ -e "$DONOR_MNT/Library/$ldir" ] && cp -a "$DONOR_MNT/Library/$ldir" "$STAGE/root_stash/Library/"
done

for lb in atc gamed; do
    [ -e "$DONOR_MNT/usr/libexec/$lb" ] && cp -a "$DONOR_MNT/usr/libexec/$lb" "$STAGE/root_stash/usr_libexec/"
done
[ -e "$DONOR_MNT/usr/sbin/aosnotifyd" ] && cp -a "$DONOR_MNT/usr/sbin/aosnotifyd" "$STAGE/root_stash/usr_sbin/"

cp -a "$BUILD/daemons_live/"*.plist "$STAGE/daemons_live/"
cp -a "$BUILD/atv_ld_scoped/"*.plist "$STAGE/atv_ld_scoped/"

cp -a "$BUILD/iOS4aTV.dylib" "$TWEAKS/core/iOS4aTV.plist" \
      "$BUILD/BTMouseEnabler.dylib" "$TWEAKS/btmouse/BTMouseEnabler.plist" \
      "$BUILD/librocketbootstrap.dylib" "$BUILD/ios4atv-switch" "$STAGE/bins/"
cp -a "$TWEAKS/settings/iOS4aTV.plist" "$STAGE/bins/iOS4aTV_settings.plist"
cp -a "$TWEAKS/settings/iOS4aTV.png" "$STAGE/bins/iOS4aTV_settings.png"
cp -a "$BUILD/switching-logo.png" "$BUILD/switching-logo-landscape.png" "$STAGE/"

cp -a "$BUILD/iOS6.appliance" \
      "$BUILD/com.apple.frontrow.appliance.ios6@720.png" \
      "$BUILD/com.apple.frontrow.appliance.ios6@1080.png" "$STAGE/tvos_appliance/"

find "$STAGE" \( -name ".DS_Store" -o -name "._*" \) -delete 2>/dev/null || true

# ------------------------------------------------------------------
# Step 5: Stream payload to Apple TV & run on-device installer
# ------------------------------------------------------------------
echo "[5/6] Streaming iOS 6 payload to /private/var/ios6 on Apple TV (this takes ~2-4 minutes)..."
atv_scp "$ROOT/scripts/install_on_atv.sh" "root@$ATV_HOST:/tmp/install_on_atv.sh"
/usr/bin/tar --no-xattrs -czf - -C "$STAGE" . | atv_ssh 'mkdir -p /private/var/ios6 && tar -xzf - -C /private/var/ios6'
rm -rf "$STAGE"

echo "[6/6] Running on-device installer & restarting AppleTV services..."
atv_ssh 'chmod +x /tmp/install_on_atv.sh && /bin/bash /tmp/install_on_atv.sh && rm -f /tmp/install_on_atv.sh'

# The Apple TV is back in Apple TV mode here, so /Applications is its real folder. Packages install there, and
# iOS 6 needs its own copy.
if [ "$WITH_MELDER" -eq 1 ]; then
    echo "  Installing Melder into iOS 6 Applications..."
    atv_ssh '
    if [ -L /Applications ]; then
        echo "  WARNING: still in iOS 6 mode, so Melder was not installed." >&2
        exit 0
    fi
    COPY=/private/var/ios6/Applications_ios6/Melder.app
    if [ ! -d /Applications/Melder.app ] && [ ! -d "$COPY" ]; then
        if ! apt-cache show com.koutsie.melder >/dev/null 2>&1; then
            echo "deb http://repo.k0.tel/ ./" > /etc/apt/sources.list.d/melder.list
        fi
        apt-get update >/dev/null 2>&1 || true
        DEBIAN_FRONTEND=noninteractive apt-get install -y --force-yes --reinstall com.koutsie.melder || true
    fi
    if [ -d /Applications/Melder.app ]; then
        # Keep a newer copy that was updated from inside iOS 6
        if [ ! -d "$COPY" ] || [ /Applications/Melder.app/Melder -nt "$COPY/Melder" ]; then
            rm -rf "$COPY"
            cp -a /Applications/Melder.app /private/var/ios6/Applications_ios6/
        fi
    elif [ ! -d "$COPY" ]; then
        echo "  WARNING: Melder could not be installed. Run the installer again, or use --with-cydia." >&2
    fi
    '
fi

if [ "$WITH_CYDIA" -eq 1 ]; then
    echo "  Installing/upgrading Cydia 1.1.30 into iOS 6 Applications..."
    atv_ssh '
    DEBIAN_FRONTEND=noninteractive apt-get install -y --force-yes cydia || true
    if [ -d /Applications/Cydia.app ] && [ ! -L /Applications ]; then
        cp -a /Applications/Cydia.app /private/var/ios6/Applications_ios6/
    fi
    if [ -f /usr/libexec/cydia/startup ] && ! grep -q "Applications_atv_parked" /usr/libexec/cydia/startup; then
        cat << "GUARD" >> /usr/libexec/cydia/startup

# iOS4aTV cold-boot safety guard: ensure stock tvOS dirs on power-cycle
rm -f /private/var/ios6/active_ios6 /var/mobile/Library/Preferences/com.ios4atv.active
if [ -L /Applications ] && [ -d /Applications_atv_parked ]; then
    rm -f /Applications && mv /Applications_atv_parked /Applications
fi
if [ -L /System/Library/Fonts ] && [ -d /System/Library/Fonts_atv_parked ]; then
    rm -f /System/Library/Fonts && mv /System/Library/Fonts_atv_parked /System/Library/Fonts
fi
[ -x /usr/libexec/substrate ] && /usr/libexec/substrate
GUARD
    fi
    '
fi

atv_ssh '
/bin/launchctl unload /System/Library/LaunchDaemons/com.apple.BTServer.plist >/dev/null 2>&1 || true
/bin/launchctl load /System/Library/LaunchDaemons/com.apple.BTServer.plist >/dev/null 2>&1 || true
killall -9 backboardd AppleTV >/dev/null 2>&1 || true
sleep 5
ps aux | grep -E "AppleTV|backboardd|BTServer" | grep -v grep || true
'

echo ""
echo "================================================================"
echo "  iOS4aTV installation complete!"
echo "  Select the 'bright0nTV' icon on your Apple TV menu to switch into"
echo "  iOS 6, and tap the 'bright0nTV' app on iOS 6 to switch back."
echo "================================================================"
