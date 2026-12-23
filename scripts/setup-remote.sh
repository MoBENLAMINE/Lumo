#!/bin/sh
# Connects Claude Code on @HOST@ to Lumo on this computer. Written by Lumo
# (Settings → Claude Code → Other machines); read it, then run it here:
#     sh connect-@HOST@.sh
# On @HOST@ it builds lumo-hook from its source (a C compiler is needed), keeps
# the token in ~/.config/lumo/remote-token and adds the hooks to Claude Code's
# settings, after a dated backup. Then it prints what to add to ~/.ssh/config.
set -eu

ssh -- '@HOST@' 'sh -s' <<'REMOTE'
set -eu
umask 077
dir="$HOME/.local/share/lumo/bin"
src=$(mktemp -d)
trap 'rm -rf "$src"' EXIT
mkdir -p "$dir" "$HOME/.config/lumo" "$HOME/.claude"
echo '@HOOK@' | base64 -d > "$src/lumo-hook.c"
echo '@PROTOCOL@' | base64 -d > "$src/protocol.h"
"${CC:-cc}" -O2 -o "$src/lumo-hook" "$src/lumo-hook.c"
mv -f "$src/lumo-hook" "$dir/lumo-hook"
printf '%s' '@TOKEN@' > "$HOME/.config/lumo/remote-token"
python3 - "$dir/lumo-hook" <<'PYTHON'
import json, os, shlex, shutil, sys, time
hook = shlex.quote(sys.argv[1])
path = os.path.expanduser("~/.claude/settings.json")
settings = {}
if os.path.exists(path):
    with open(path) as f:
        settings = json.load(f)  # not valid JSON: stop here, touch nothing
    shutil.copy2(path, path + time.strftime(".lumo-backup-%Y%m%d-%H%M%S"))
hooks = settings.setdefault("hooks", {})
waits = ("PermissionRequest", "Stop")
for event in ("SessionStart", "SessionEnd", "UserPromptSubmit", "PreToolUse", "PostToolUse", "PostToolUseFailure",
              "PermissionRequest", "Notification", "Stop", "StopFailure", "SubagentStart", "SubagentStop"):
    groups = [g for g in hooks.get(event, []) if not any("lumo-hook" in h.get("command", "") for h in g.get("hooks", []))]
    groups.append({"hooks": [{"type": "command", "command": f"{hook} {event}", "timeout": @TIMEOUT@ if event in waits else 10}]})
    hooks[event] = groups
with open(path + ".new", "w") as f:
    json.dump(settings, f, indent=2)
os.replace(path + ".new", path)
PYTHON
echo "@HOST@ is ready. Add this to ~/.ssh/config on your computer, then connect again:"
echo
echo "Host @HOST@"
echo "    RemoteForward ${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/lumo.sock 127.0.0.1:@PORT@"
echo
echo "If a dropped connection leaves the old socket behind, delete it on @HOST@"
echo "(or set StreamLocalBindUnlink yes in its /etc/ssh/sshd_config)."
REMOTE
