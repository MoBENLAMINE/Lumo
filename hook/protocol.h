/*
 * What lumo-hook (C) and the app (C++) must agree on. Change it here only.
 */
#pragma once

/* The longest the hook waits for a click on a permission request. How long a
 * request really stays up is a setting; the app closes the connection then. */
#define LUMO_DECISION_MS 1810000
/* The app gives up a little earlier, so the hook always hears back first. */
#define LUMO_APP_MAX_DECISION_MS (LUMO_DECISION_MS - 10000)
/* How long a request stays up unless you pick something else in Settings. */
#define LUMO_APP_DECISION_MS 105000
/* A waiting hook must see a first byte from the app this soon (the app sends a
 * newline at once): an app that is stuck never holds an agent up for longer. */
#define LUMO_ACK_MS 5000
/* The timeout written into ~/.claude/settings.json for that hook, in seconds:
 * Claude Code must never kill the hook while it is still waiting. */
#define LUMO_PERMISSION_HOOK_TIMEOUT_S (LUMO_DECISION_MS / 1000 + 10)
/* Largest payload either side accepts. */
#define LUMO_MAX_PAYLOAD (8 * 1024 * 1024)
/* Largest header line. */
#define LUMO_MAX_HEADER 8192
