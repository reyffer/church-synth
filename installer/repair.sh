#!/bin/zsh
# Church Synth: clean install for a Mac, in one line pasted into Terminal:
#
#   curl -fsSL https://raw.githubusercontent.com/reyffer/church-synth/main/installer/repair.sh | zsh
#
# Downloads the newest approved version, moves every other copy of Church Synth out of the
# plug-in folders (user and shared), installs the new one and checks it. Doesn't touch
# concerts, presets or other plug-ins. Safe to run again.
# At the end a short report is on the clipboard, to paste into a message.

# Everything is in functions: the script arrives through a pipe, so nothing runs until all of it is here.
ZIP_URL="${CS_ZIP_URL:-https://github.com/reyffer/church-synth/releases/latest/download/ChurchSynth-Mac-Installer.zip}"
SHARED="/Library/Audio/Plug-Ins"
MINE="$HOME/Library/Audio/Plug-Ins"
AU="$MINE/Components/Church Synth.component"
VST3="$MINE/VST3/Church Synth.vst3"
KEEP_ROOT="$HOME/Library/Application Support/Church Synth/Old copies"
REPORT=""

say_() { print -r -- "$1"; }
note() { REPORT+="$1"$'\n'; }
version_of() { /usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$1/Contents/Info.plist" 2>/dev/null || print "?"; }

# Every copy of the synth a music app could find, whatever it was renamed to (one path per line).
copies() {
    local d
    for d in "$SHARED/Components" "$SHARED/VST3" "$MINE/Components" "$MINE/VST3"; do
        [[ -d "$d" ]] && find "$d" -maxdepth 3 \( -iname 'church*synth*.component' -o -iname 'church*synth*.vst3' \) -prune -print 2>/dev/null
    done
}

# Runs a small script as administrator: password window first, Terminal's own question if that fails.
as_admin() {
    if sudo -n true 2>/dev/null; then sudo /bin/sh "$1"; return; fi
    say_ ""
    say_ "   >>> A window asks for the password of this Mac. Type it and press OK. <<<"
    /usr/bin/osascript - "$1" >/dev/null 2>&1 <<'OSA' && return 0
on run argv
    do shell script "/bin/sh " & quoted form of (item 1 of argv) with prompt "Church Synth: remove the old copies from this Mac." with administrator privileges
end run
OSA
    say_ ""
    say_ "   >>> That didn't work. Type the password of this Mac here and press Return. <<<"
    say_ "   >>> (Nothing appears while you type. That's normal.)                      <<<"
    sudo /bin/sh "$1" </dev/tty
}

finish() { # OK | PROBLEM, message
    note "RESULT: $1 - $2"
    say_ ""
    say_ "=============================================================="
    if [[ "$1" == OK ]]; then say_ "   IT WORKED"; else say_ "   NOT FINISHED"; fi
    say_ "   $2"
    say_ "=============================================================="
    if print -rn -- "$REPORT" | pbcopy 2>/dev/null; then
        say_ ""
        say_ "A short report was copied. Please paste it (Cmd-V) in a message to Reyffer."
    fi
    say_ ""
    [[ "$1" == OK ]]
}

main() {
    local app tmp new p dest keep admin n=0 cmd left out
    say_ ""
    say_ "Church Synth: clean install"
    say_ ""
    if [[ "$(uname)" != Darwin ]]; then say_ "This is for a Mac."; return 1; fi
    note "Church Synth repair, $(date '+%d %b %Y %H:%M')"
    note "macOS $(sw_vers -productVersion), $(uname -m), account $(id -un), $(id -Gn | grep -qw admin && print administrator || print 'NOT administrator')"

    for app in "MainStage" "Logic Pro" "Logic Pro X" "REAPER"; do
        if pgrep -x "$app" >/dev/null; then
            finish PROBLEM "$app is open. Quit it (if it asks to save, choose DON'T SAVE), then paste the line again."
            return
        fi
    done

    tmp="$(mktemp -d)" || { finish PROBLEM "No temporary folder."; return; }
    say_ "1 of 4  Downloading the new version..."
    if ! curl -fL --retry 3 --progress-bar -o "$tmp/cs.zip" "$ZIP_URL" || ! unzip -q "$tmp/cs.zip" -d "$tmp/new"; then
        finish PROBLEM "The download failed. Check the internet connection, then paste the line again. Nothing was changed."
        return
    fi
    new="$(find "$tmp/new" -maxdepth 2 -name 'Church Synth.component' | head -1)"
    new="${new:h}"
    if [[ ! -d "$new/Church Synth.component" || ! -d "$new/Church Synth.vst3" ]] \
        || ! codesign --verify --strict "$new/Church Synth.component" 2>/dev/null; then
        finish PROBLEM "The download is damaged. Paste the line again. Nothing was changed."
        return
    fi

    say_ "2 of 4  Removing old copies..."
    keep="$KEEP_ROOT/$(date '+%Y-%m-%d %H.%M.%S')"
    admin="$tmp/admin.sh"
    : > "$admin"
    mkdir -p "$keep"
    while IFS= read -r p; do
        [[ -n "$p" ]] || continue
        (( n++ ))
        say_ "        found v$(version_of "$p"): $p"
        note "found v$(version_of "$p"): $p"
        dest="$keep/$n ${p:t}"
        # Plain move if it's ours, otherwise on the administrator's list.
        [[ -O "$p" && -w "${p:h}" ]] && mv "$p" "$dest" 2>/dev/null && continue
        print -r -- "/bin/mv ${(qq)p} ${(qq)dest}" >> "$admin"
    done < <(copies)
    (( n )) || { say_ "        none found"; note "no copy was installed"; }
    # A plug-in folder that belongs to someone else would stop the installation.
    for p in "$MINE" "$MINE/Components" "$MINE/VST3"; do
        mkdir -p "$p" 2>/dev/null
        [[ -d "$p" && -w "$p" ]] && continue
        note "folder not ours: $p"
        print -r -- "/bin/mkdir -p ${(qq)p}; /usr/sbin/chown $(id -u) ${(qq)p}; /bin/chmod u+rwx ${(qq)p}" >> "$admin"
    done
    if [[ -s "$admin" ]]; then
        print -r -- "/usr/sbin/chown -R $(id -u) ${(qq)keep}" >> "$admin"
        as_admin "$admin"
    fi
    left="$(copies)"
    if [[ -n "$left" ]]; then
        note "still there: $left"
        finish PROBLEM "An old copy could not be removed (was the password right?). Paste the line again."
        return
    fi

    say_ "3 of 4  Installing..."
    if ! ditto "$new/Church Synth.component" "$AU" || ! ditto "$new/Church Synth.vst3" "$VST3"; then
        finish PROBLEM "The new version could not be copied."
        return
    fi
    for p in "$AU" "$VST3"; do
        xattr -dr com.apple.quarantine "$p" 2>/dev/null
        codesign --force --deep -s - "$p" 2>/dev/null
    done
    killall -9 AudioComponentRegistrar 2>/dev/null
    sleep 2

    say_ "4 of 4  Checking it with Apple's test (up to a minute)..."
    note "installed v$(version_of "$AU")"
    out="$(auval -v aumu Chsy Ryfr 2>&1 </dev/null)"
    if [[ "$out" != *"AU VALIDATION SUCCEEDED"* ]]; then
        note "$(print -r -- "$out" | tail -25)"
        finish PROBLEM "The new version is in place but didn't pass Apple's test. Restart the Mac and paste the line again."
        return
    fi
    note "Apple's test: passed"
    finish OK "Church Synth v$(version_of "$AU") is installed. Now RESTART THE MAC, then open MainStage."
}

main
