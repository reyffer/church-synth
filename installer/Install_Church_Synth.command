#!/bin/zsh
# Installs Church Synth (Audio Unit and VST3) for the current user and makes
# MainStage / Logic rescan it. Double-click it (the first time: right-click > Open).
set -e
cd "$(dirname "$0")"

AU="$HOME/Library/Audio/Plug-Ins/Components"
VST3="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$AU" "$VST3"
rm -rf "$AU/Church Synth.component" "$VST3/Church Synth.vst3"
cp -R "Church Synth.component" "$AU/"
cp -R "Church Synth.vst3" "$VST3/"

# Files downloaded or copied from another Mac are quarantined; clear that and re-sign locally.
for p in "$AU/Church Synth.component" "$VST3/Church Synth.vst3"; do
    xattr -dr com.apple.quarantine "$p" 2>/dev/null || true
    codesign --force --deep -s - "$p"
done

# There may only be one copy: music apps also look in the Mac's shared plug-in folder and may
# open an old one from there. Move it out of the way (macOS asks for the password).
OLD=()
for p in "/Library/Audio/Plug-Ins/Components/Church Synth.component" "/Library/Audio/Plug-Ins/VST3/Church Synth.vst3"; do
    [[ -e "$p" ]] && OLD+=("$p")
done
LEFT=0
if (( ${#OLD} )); then
    echo ""
    echo "This Mac has an old copy of Church Synth in its shared plug-in folder. Removing it:"
    echo "please type your Mac password in the window that opens."
    KEEP="$HOME/Library/Application Support/Church Synth/Old shared copy"
    rm -rf "$KEEP"; mkdir -p "$KEEP"
    CMD=""
    for p in $OLD; do CMD+="/bin/mv ${(qq)p} ${(qq)KEEP}/ && "; done
    CMD+="/usr/sbin/chown -R ${(qq)USER} ${(qq)KEEP}"
    if sudo -n true 2>/dev/null; then
        sudo /bin/sh -c "$CMD" || true
    else
        /usr/bin/osascript - "$CMD" >/dev/null 2>&1 <<'OSA' || true
on run argv
    do shell script (item 1 of argv) with prompt "Church Synth wants to remove an old copy of itself from this Mac's shared plug-in folder." with administrator privileges
end run
OSA
    fi
    for p in $OLD; do [[ -e "$p" ]] && LEFT=1; done
fi

# Make macOS pick up the new Audio Unit.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Validating..."
if auval -v aumu Chsy Ryfr | grep -q "AU VALIDATION SUCCEEDED"; then
    echo "Church Synth $(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$AU/Church Synth.component/Contents/Info.plist") is installed and passed validation (Audio Unit and VST3)."
    echo "Quit MainStage completely (Cmd-Q) and reopen it, then find it under AU Instruments > Reyffer > Church Synth."
else
    echo "Installed, but validation did not pass. Run this for details:"
    echo "  auval -v aumu Chsy Ryfr"
fi
if (( LEFT )); then
    echo ""
    echo "ONE THING LEFT: the old copy is still in the shared plug-in folder, and MainStage may"
    echo "open that one. Run this installer again and type your Mac password when asked."
fi
