#!/bin/bash
set -euo pipefail

IOS6="/private/var/ios6"
echo "[ATV 1/7] Verifying payload at $IOS6..."
if [ ! -f "$IOS6/caches/ipad_dyld_shared_cache_armv7" ] && [ ! -f "$IOS6/caches/ipad_cache/dyld_shared_cache_armv7" ]; then
    echo "ERROR: ipad_dyld_shared_cache_armv7 missing!"
    exit 1
fi

echo "[ATV 2/7] Configuring private iPad dyld cache dir ($IOS6/caches/ipad_cache)..."
mkdir -p "$IOS6/caches/ipad_cache"
if [ -f "$IOS6/caches/ipad_dyld_shared_cache_armv7" ] && [ ! -L "$IOS6/caches/ipad_dyld_shared_cache_armv7" ]; then
    mv -f "$IOS6/caches/ipad_dyld_shared_cache_armv7" "$IOS6/caches/ipad_cache/dyld_shared_cache_armv7"
    ln -s "$IOS6/caches/ipad_cache/dyld_shared_cache_armv7" "$IOS6/caches/ipad_dyld_shared_cache_armv7"
fi

echo "[ATV 3/7] Installing iOS6.appliance + custom icons onto stock /Applications/AppleTV.app & unlocking Seatbelt..."
ATV_APP="/Applications/AppleTV.app"
[ -d /Applications_atv_parked/AppleTV.app ] && ATV_APP="/Applications_atv_parked/AppleTV.app"

if [ -f "$IOS6/tvos_appliance/iOS6.appliance" ]; then
    cp -f "$IOS6/tvos_appliance/iOS6.appliance" "$ATV_APP/iOS6.appliance"
    chown root:admin "$ATV_APP/iOS6.appliance"
    chmod 644 "$ATV_APP/iOS6.appliance"
fi
cp -f "$IOS6/tvos_appliance/com.apple.frontrow.appliance.ios6@720.png" "$ATV_APP/"
cp -f "$IOS6/tvos_appliance/com.apple.frontrow.appliance.ios6@1080.png" "$ATV_APP/"
chown root:admin "$ATV_APP/com.apple.frontrow.appliance.ios6@720.png" "$ATV_APP/com.apple.frontrow.appliance.ios6@1080.png"
chmod 644 "$ATV_APP/com.apple.frontrow.appliance.ios6@720.png" "$ATV_APP/com.apple.frontrow.appliance.ios6@1080.png"

if ldid -e "$ATV_APP/AppleTV" | grep -q "seatbelt-profiles"; then
    ldid -e "$ATV_APP/AppleTV" > /tmp/atv_ent.xml
    sed '/seatbelt-profiles/{N;N;N;d;}' /tmp/atv_ent.xml > /tmp/atv_ent_patched.xml
    ldid -S/tmp/atv_ent_patched.xml "$ATV_APP/AppleTV"
    rm -f /tmp/atv_ent.xml /tmp/atv_ent_patched.xml
fi

if [ -f /usr/sbin/BTServer ] && ldid -e /usr/sbin/BTServer | grep -q "seatbelt-profiles"; then
    [ -f /usr/sbin/BTServer.orig_sb ] || cp -p /usr/sbin/BTServer /usr/sbin/BTServer.orig_sb
    ldid -e /usr/sbin/BTServer > /tmp/bt_ent.xml
    sed '/seatbelt-profiles/{N;N;N;d;}' /tmp/bt_ent.xml > /tmp/bt_ent_patched.xml
    ldid -S/tmp/bt_ent_patched.xml /usr/sbin/BTServer
    rm -f /tmp/bt_ent.xml /tmp/bt_ent_patched.xml
fi

echo "[ATV 4/7] Linking SpringBoard.app, Wallpapers, Keyboards, PreferenceBundles, & UI Framework resources..."
if [ -d /System/Library/CoreServices/SpringBoard.app ] && [ ! -L /System/Library/CoreServices/SpringBoard.app ]; then
    cp -p /System/Library/CoreServices/SpringBoard.app/MousePointer*.png "$IOS6/root_stash/CoreServices/SpringBoard.app/" 2>/dev/null || true
    rm -rf /System/Library/CoreServices/SpringBoard.app
fi
ln -sfn "$IOS6/root_stash/CoreServices/SpringBoard.app" /System/Library/CoreServices/SpringBoard.app
ln -sfn "$IOS6/root_stash/CoreServices/AssistiveTouch.app" /System/Library/CoreServices/AssistiveTouch.app
ln -sfn "$IOS6/root_stash/CoreServices/VoiceOverTouch.app" /System/Library/CoreServices/VoiceOverTouch.app

# ONLY link UI-scoped SystemLibrary bundles (never UserEventPlugins or DataClassMigrators!)
for base in TextInput LinguisticData PreferenceBundles AccessibilityBundles \
            SpringBoardPlugins WeeAppPlugins BulletinBoardPlugins SetupAssistantBundles \
            KeyboardLayouts "Operator Bundles" UsageBundles Audio; do
    sdir="$IOS6/root_stash/SystemLibrary/$base"
    [ -e "$sdir" ] || continue
    target="/System/Library/$base"
    if [ ! -e "$target" ] && [ ! -L "$target" ]; then
        ln -s "$sdir" "$target"
    elif [ -d "$target" ] && [ ! -L "$target" ]; then
        for sub in "$sdir/"*; do
            [ -e "$sub" ] || continue
            sbase="$(basename "$sub")"
            [ -e "$target/$sbase" ] || ln -s "$sub" "$target/$sbase"
        done
    fi
done

for ldir in "$IOS6/root_stash/Library/"*; do
    [ -e "$ldir" ] || continue
    base="$(basename "$ldir")"
    target="/Library/$base"
    if [ ! -e "$target" ] && [ ! -L "$target" ]; then
        ln -s "$ldir" "$target"
    elif [ -d "$target" ] && [ ! -L "$target" ]; then
        for sub in "$ldir/"*; do
            [ -e "$sub" ] || continue
            sbase="$(basename "$sub")"
            [ -e "$target/$sbase" ] || ln -s "$sub" "$target/$sbase"
        done
    fi
done

for fw_group in "Frameworks_full:/System/Library/Frameworks" "PrivateFrameworks_full:/System/Library/PrivateFrameworks"; do
    src_root="$IOS6/root_stash/${fw_group%%:*}"
    dst_root="${fw_group##*:}"
    for fw in "$src_root/"*; do
        [ -e "$fw" ] || continue
        fbase="$(basename "$fw")"
        if [ ! -e "$dst_root/$fbase" ] && [ ! -L "$dst_root/$fbase" ]; then
            ln -s "$fw" "$dst_root/$fbase"
        elif [ -d "$dst_root/$fbase" ] && [ ! -L "$dst_root/$fbase" ]; then
            for item in "$fw/"*; do
                [ -e "$item" ] || continue
                ibase="$(basename "$item")"
                if [ ! -e "$dst_root/$fbase/$ibase" ] && [ ! -L "$dst_root/$fbase/$ibase" ]; then
                    ln -s "$item" "$dst_root/$fbase/$ibase"
                fi
            done
        fi
    done
done

for lb in "$IOS6/root_stash/usr_libexec/"*; do
    [ -e "$lb" ] || continue
    b="$(basename "$lb")"
    [ -e "/usr/libexec/$b" ] || ln -s "$lb" "/usr/libexec/$b"
done
for sb in "$IOS6/root_stash/usr_sbin/"*; do
    [ -e "$sb" ] || continue
    b="$(basename "$sb")"
    [ -e "/usr/sbin/$b" ] || ln -s "$sb" "/usr/sbin/$b"
done

echo "[ATV 5/7] Installing live switcher, tweaks (iOS4aTV + BTMouseEnabler), RocketBootstrap shim, & scoped LaunchDaemons..."
mkdir -p /usr/local/bin /Library/MobileSubstrate/DynamicLibraries
cp -f "$IOS6/bins/ios4atv-switch" /usr/local/bin/ios4atv-switch
chown root:wheel /usr/local/bin/ios4atv-switch
ldid -S /usr/local/bin/ios4atv-switch
chmod 4755 /usr/local/bin/ios4atv-switch

for twk in iOS4aTV BTMouseEnabler; do
    if [ -f "$IOS6/bins/${twk}.dylib" ]; then
        cp -f "$IOS6/bins/${twk}.dylib" "/Library/MobileSubstrate/DynamicLibraries/${twk}.dylib"
        cp -f "$IOS6/bins/${twk}.plist" "/Library/MobileSubstrate/DynamicLibraries/${twk}.plist"
        chown root:wheel "/Library/MobileSubstrate/DynamicLibraries/${twk}.dylib" "/Library/MobileSubstrate/DynamicLibraries/${twk}.plist"
        ldid -S "/Library/MobileSubstrate/DynamicLibraries/${twk}.dylib"
        chmod 755 "/Library/MobileSubstrate/DynamicLibraries/${twk}.dylib"
        chmod 644 "/Library/MobileSubstrate/DynamicLibraries/${twk}.plist"
    fi
done

# Logo that Apple's backboardd shows when the Home Screen restarts. It turns the picture with the landscape screen,
# so this copy is turned the other way. iOS4aTV.dylib shows the upright one while switching.
if [ -f "$IOS6/switching-logo-landscape.png" ]; then
    mkdir -p /usr/share/progressui/images-1x
    cp -f "$IOS6/switching-logo-landscape.png" /usr/share/progressui/images-1x/applelogo.png
    chown -R root:wheel /usr/share/progressui/images-1x
    chmod 755 /usr/share/progressui/images-1x
    chmod 644 /usr/share/progressui/images-1x/applelogo.png "$IOS6/switching-logo.png"
fi

# The bright0nTV page in Settings (needs the preferenceloader package)
if [ -f "$IOS6/bins/iOS4aTV_settings.plist" ]; then
    mkdir -p /Library/PreferenceLoader/Preferences
    cp -f "$IOS6/bins/iOS4aTV_settings.plist" /Library/PreferenceLoader/Preferences/iOS4aTV.plist
    cp -f "$IOS6/bins/iOS4aTV_settings.png" /Library/PreferenceLoader/Preferences/iOS4aTV.png
    chown root:wheel /Library/PreferenceLoader/Preferences/iOS4aTV.plist /Library/PreferenceLoader/Preferences/iOS4aTV.png
    chmod 644 /Library/PreferenceLoader/Preferences/iOS4aTV.plist /Library/PreferenceLoader/Preferences/iOS4aTV.png
fi

# MouseSupport needs /usr/lib/librocketbootstrap.dylib. If another tweak brings the real RocketBootstrap package, dpkg
# would replace this file, and delete it when that package is removed, which would stop the mouse. A diversion makes dpkg
# put the package's copy next to ours instead. Ours has the same functions.
if [ -f "$IOS6/bins/librocketbootstrap.dylib" ]; then
    RBS=/usr/lib/librocketbootstrap.dylib
    DIVERSIONS=/var/lib/dpkg/diversions
    if ! grep -qx "$RBS" "$DIVERSIONS" 2>/dev/null; then
        if dpkg -S "$RBS" >/dev/null 2>&1 && [ -e "$RBS" ]; then
            mv -f "$RBS" "$RBS.package"
        fi
        # Each diversion is three lines: the file, where packages put it instead, and ":" for "every package"
        { cat "$DIVERSIONS" 2>/dev/null || true; printf '%s\n' "$RBS" "$RBS.package" ":"; } > "$DIVERSIONS.ios4atv"
        chmod 644 "$DIVERSIONS.ios4atv"
        mv -f "$DIVERSIONS.ios4atv" "$DIVERSIONS"
    fi
    cp -f "$IOS6/bins/librocketbootstrap.dylib" "$RBS.new"
    chown root:wheel "$RBS.new"
    ldid -S "$RBS.new"
    chmod 755 "$RBS.new"
    mv -f "$RBS.new" "$RBS"
fi

if [ -d "$IOS6/atv_ld_scoped" ]; then
    for pl in "$IOS6/atv_ld_scoped/"*.plist; do
        [ -f "$pl" ] || continue
        base="$(basename "$pl")"
        [ -f "/System/Library/LaunchDaemons/${base}.orig" ] || cp -p "/System/Library/LaunchDaemons/$base" "/System/Library/LaunchDaemons/${base}.orig" 2>/dev/null || true
        cp -f "$pl" "/System/Library/LaunchDaemons/$base"
        chown root:wheel "/System/Library/LaunchDaemons/$base"
        chmod 644 "/System/Library/LaunchDaemons/$base"
    done
fi

ldid -S "$IOS6/Applications_ios6/SwitchToTV.app/SwitchToTV"
chmod 755 "$IOS6/Applications_ios6/SwitchToTV.app/SwitchToTV"

echo "[ATV 6/7] Installing cold-boot recovery guard in /usr/libexec/cydia/startup..."
if [ -f /usr/libexec/cydia/startup ] && ! grep -q "Applications_atv_parked" /usr/libexec/cydia/startup; then
    cat << 'GUARD' >> /usr/libexec/cydia/startup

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
rm -rf "$IOS6/Applications_ios6/WhatsNew.app"
rm -rf /var/mobile/Library/Caches/AppleTV/MainMenu/* /var/mobile/Library/Caches/AppleTV/Images/* 2>/dev/null || true

echo "[ATV 7/7] Normalizing ownership (root:wheel) & checking disk space..."
chown -R root:wheel "$IOS6/caches" "$IOS6/Applications_ios6" "$IOS6/root_stash" "$IOS6/System_Fonts" "$IOS6/daemons_live"
sync
df -h
echo "IOS4ATV_INSTALL_COMPLETE"
