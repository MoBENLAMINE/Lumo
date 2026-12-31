/*
 * lumo-hook — the relay Claude Code (or any agent) runs on each hook event.
 *
 *   lumo-hook [--agent NAME] EVENT      a hook event, JSON on stdin
 *   lumo-hook --statusline              Claude Code's status line command
 *
 * Wire format to the app ($XDG_RUNTIME_DIR/lumo.sock on Linux, the named pipe
 * \\.\pipe\lumo-<user> on Windows):
 *   line 1: {"agent":"…","event":"…","ppid":N,"pids":[…],"term":"…","tab":{…},"host":"…","token":"…","len":N}
 *           tab: what finds the session's own terminal tab again (tmux, Konsole, kitty, WezTerm)
 *           host, token: only for a session on another machine (see src/RemoteAgents.h)
 *   then exactly `len` bytes of raw payload.
 * For a PermissionRequest or a Stop the app may answer with the exact line to
 * print on stdout (after a newline that says "I'm here"); anything else gets no
 * answer.
 *
 * Hard rule: never block the agent. No socket, a socket owned by someone
 * else, or no answer in time all mean "no opinion": print nothing, exit 0.
 */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#else
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#endif

#include "protocol.h"

#define CONNECT_MS 300
#define SEND_MS 2000
#define DECISION_MS LUMO_DECISION_MS
#define MAX_PAYLOAD LUMO_MAX_PAYLOAD
#define MAX_REPLY (1024 * 1024)

/* Grows `buf` (of `*cap` bytes) to hold at least one more byte past `n`. */
static char *grow(char *buf, size_t *cap, size_t limit) {
    if (*cap >= limit) return NULL;
    char *grown = realloc(buf, *cap * 2);
    if (grown) *cap *= 2;
    return grown;
}

#ifdef _WIN32
/* ------------------------------------------------------------------ Windows */

typedef HANDLE conn_t;
#define NO_CONN INVALID_HANDLE_VALUE

/* Milliseconds since the hook started: `long` is 32 bits on Windows, too
 * small for the time since boot. */
static long now_ms(void) {
    static ULONGLONG start = 0;
    if (!start) start = GetTickCount64();
    return (long)(GetTickCount64() - start);
}

static char *read_stream(FILE *f, size_t *len) {
    size_t cap = 64 * 1024, n = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    for (;;) {
        if (n == cap) {
            char *grown = grow(buf, &cap, MAX_PAYLOAD);
            if (!grown) break;
            buf = grown;
        }
        size_t r = fread(buf + n, 1, cap - n, f);
        if (r == 0) break;
        n += r;
    }
    *len = n;
    return buf;
}

/* Whether process `pid` runs as the same user as us: the pipe could have been
 * created by someone else first, and only our own Lumo may answer. */
static int same_user(DWORD pid) {
    int same = 0;
    HANDLE self = NULL, other = NULL, proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    union { TOKEN_USER user; char raw[256]; } a, b;
    DWORD n;
    if (proc && OpenProcessToken(proc, TOKEN_QUERY, &other) && OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &self) &&
        GetTokenInformation(other, TokenUser, &a, sizeof a, &n) && GetTokenInformation(self, TokenUser, &b, sizeof b, &n))
        same = EqualSid(a.user.User.Sid, b.user.User.Sid) ? 1 : 0;
    if (self) CloseHandle(self);
    if (other) CloseHandle(other);
    if (proc) CloseHandle(proc);
    return same;
}

/* \\.\pipe\lumo-<user>, as HookServer::socketPath() names it ($LUMO_PIPE in tests). */
static int pipe_path(wchar_t *out, size_t cap) {
    const wchar_t *forced = _wgetenv(L"LUMO_PIPE");
    wchar_t user[257];
    DWORD n = 257;
    if (forced && *forced) return _snwprintf_s(out, cap, _TRUNCATE, L"\\\\.\\pipe\\%ls", forced) > 0 ? 0 : -1;
    if (!GetUserNameW(user, &n)) return -1;
    return _snwprintf_s(out, cap, _TRUNCATE, L"\\\\.\\pipe\\lumo-%ls", user) > 0 ? 0 : -1;
}

static conn_t connect_app(void) {
    wchar_t path[400];
    if (pipe_path(path, sizeof path / sizeof *path) != 0) return NO_CONN;
    long deadline = now_ms() + CONNECT_MS;
    for (;;) {
        HANDLE h = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                               FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            ULONG server = 0;
            if (!GetNamedPipeServerProcessId(h, &server) || !same_user(server)) {
                CloseHandle(h);
                return NO_CONN;
            }
            return h;
        }
        /* Only a busy pipe is worth a wait; anything else means nobody's home. */
        long left = deadline - now_ms();
        if (GetLastError() != ERROR_PIPE_BUSY || left <= 0) return NO_CONN;
        WaitNamedPipeW(path, (DWORD)left);
    }
}

/* Waits for an overlapped call until `deadline`; 1 when it completed, with *n bytes. */
static int finish_io(HANDLE h, OVERLAPPED *ov, BOOL started, DWORD *n, long deadline) {
    if (!started) {
        if (GetLastError() != ERROR_IO_PENDING) return 0;
        long left = deadline - now_ms();
        if (WaitForSingleObject(ov->hEvent, left > 0 ? (DWORD)left : 0) != WAIT_OBJECT_0) {
            CancelIo(h);
            GetOverlappedResult(h, ov, n, TRUE);
            return 0;
        }
    }
    return GetOverlappedResult(h, ov, n, FALSE) ? 1 : 0;
}

static int send_all(conn_t h, const char *buf, size_t len, long deadline) {
    OVERLAPPED ov = {0};
    ov.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!ov.hEvent) return -1;
    int rc = 0;
    while (len) {
        DWORD n = 0, chunk = len > 65536 ? 65536 : (DWORD)len;
        ResetEvent(ov.hEvent);
        if (!finish_io(h, &ov, WriteFile(h, buf, chunk, NULL, &ov), &n, deadline) || n == 0) {
            rc = -1;
            break;
        }
        buf += n;
        len -= n;
    }
    CloseHandle(ov.hEvent);
    return rc;
}

/* Bytes read (>0), or 0 once the app closed the pipe or `deadline` passed. */
static long recv_some(conn_t h, char *buf, size_t cap, long deadline) {
    OVERLAPPED ov = {0};
    ov.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!ov.hEvent) return 0;
    DWORD n = 0;
    int ok = finish_io(h, &ov, ReadFile(h, buf, (DWORD)cap, NULL, &ov), &n, deadline);
    CloseHandle(ov.hEvent);
    return ok ? (long)n : 0;
}

static void close_conn(conn_t h) { CloseHandle(h); }

/* The chain of parent processes (shell, terminal, editor…), so the app can
 * bring the session's window forward. Written as a JSON array into `out`. */
static int parent_of(HANDLE snap, DWORD pid) {
    PROCESSENTRY32W e;
    e.dwSize = sizeof e;
    for (BOOL more = Process32FirstW(snap, &e); more; more = Process32NextW(snap, &e))
        if (e.th32ProcessID == pid) return (int)e.th32ParentProcessID;
    return 0;
}

static int parent_pid(void) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    int ppid = parent_of(snap, GetCurrentProcessId());
    CloseHandle(snap);
    return ppid;
}

static void ancestors(char *out, size_t cap) {
    size_t n = (size_t)snprintf(out, cap, "[");
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        int pid = parent_of(snap, GetCurrentProcessId());
        for (int depth = 0; depth < 12 && pid > 4 && n + 16 < cap; depth++) {
            n += (size_t)snprintf(out + n, cap - n, "%s%d", depth ? "," : "", pid);
            int ppid = parent_of(snap, (DWORD)pid);
            if (ppid == pid) break;
            pid = ppid;
        }
        CloseHandle(snap);
    }
    snprintf(out + n, cap - n, "]");
}

static const char *home_dir(void) {
    const char *home = getenv("USERPROFILE");
    return home ? home : getenv("HOME");
}

#define popen _popen
#define pclose _pclose

#else
/* ------------------------------------------------------------------ Linux */

typedef int conn_t;
#define NO_CONN (-1)
static long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

static char *read_all(int fd, size_t *len) {
    size_t cap = 64 * 1024, n = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    for (;;) {
        if (n == cap) {
            if (cap >= MAX_PAYLOAD) break;
            cap *= 2;
            char *grown = realloc(buf, cap);
            if (!grown) break;
            buf = grown;
        }
        ssize_t r = read(fd, buf + n, cap - n);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        n += (size_t)r;
    }
    *len = n;
    return buf;
}

/* $XDG_RUNTIME_DIR must be ours and closed to everyone else. */
static int socket_path(char *out, size_t cap) {
    const char *dir = getenv("XDG_RUNTIME_DIR");
    char fallback[64];
    if (!dir || dir[0] != '/') {
        snprintf(fallback, sizeof fallback, "/run/user/%u", getuid());
        dir = fallback;
    }
    struct stat st;
    if (lstat(dir, &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != getuid() || (st.st_mode & 077))
        return -1;
    int n = snprintf(out, cap, "%s/lumo.sock", dir);
    return (n > 0 && (size_t)n < cap) ? 0 : -1;
}

static int wait_fd(int fd, short events, long deadline) {
    for (;;) {
        long left = deadline - now_ms();
        if (left <= 0) return 0;
        struct pollfd p = {fd, events, 0};
        int r = poll(&p, 1, (int)left);
        if (r < 0 && errno == EINTR) continue;
        return r > 0;
    }
}

static int connect_app(void) {
    struct sockaddr_un addr = {.sun_family = AF_UNIX};
    if (socket_path(addr.sun_path, sizeof addr.sun_path) != 0) return -1;
    long deadline = now_ms() + CONNECT_MS;
    for (;;) {
        int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
        if (fd < 0) return -1;
        if (connect(fd, (struct sockaddr *)&addr, sizeof addr) == 0) {
            struct ucred cred;
            socklen_t len = sizeof cred;
            if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0 || cred.uid != getuid()) {
                close(fd);
                return -1;
            }
            return fd;
        }
        int err = errno;
        close(fd);
        /* Only a full backlog is worth a retry; anything else means nobody's home. */
        if (err != EAGAIN || now_ms() >= deadline) return -1;
        usleep(15000);
    }
}

static int send_all(int fd, const char *buf, size_t len, long deadline) {
    while (len) {
        if (!wait_fd(fd, POLLOUT, deadline)) return -1;
        ssize_t w = send(fd, buf, len, MSG_NOSIGNAL);
        if (w < 0 && (errno == EINTR || errno == EAGAIN)) continue;
        if (w <= 0) return -1;
        buf += w;
        len -= (size_t)w;
    }
    return 0;
}


static long recv_some(conn_t fd, char *buf, size_t cap, long deadline) {
    for (;;) {
        if (!wait_fd(fd, POLLIN, deadline)) return 0;
        ssize_t r = recv(fd, buf, cap, 0);
        if (r < 0 && (errno == EINTR || errno == EAGAIN)) continue;
        return r > 0 ? (long)r : 0;
    }
}

static void close_conn(conn_t fd) { close(fd); }

static int parent_pid(void) { return (int)getppid(); }

/* The chain of parent processes (shell, terminal, editor…), so the app can
 * bring the session's window forward. Written as a JSON array into `out`. */
static void ancestors(char *out, size_t cap) {
    size_t n = (size_t)snprintf(out, cap, "[");
    int pid = (int)getppid();
    for (int depth = 0; depth < 12 && pid > 1 && n + 16 < cap; depth++) {
        n += (size_t)snprintf(out + n, cap - n, "%s%d", depth ? "," : "", pid);
        char path[64], buf[512];
        snprintf(path, sizeof path, "/proc/%d/stat", pid);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd < 0) break;
        ssize_t r = read(fd, buf, sizeof buf - 1);
        close(fd);
        if (r <= 0) break;
        buf[r] = 0;
        /* "pid (comm) state ppid …": comm may hold spaces, so start after the last ')'. */
        char *end = strrchr(buf, ')');
        int ppid = 0;
        if (!end || sscanf(end + 1, " %*c %d", &ppid) != 1) break;
        pid = ppid;
    }
    snprintf(out + n, cap - n, "]");
}

static const char *home_dir(void) { return getenv("HOME"); }

static char *read_stream(FILE *f, size_t *len) { return read_all(fileno(f), len); }

#endif

/* Keep only [A-Za-z0-9._-] so the header never needs escaping. */
static void sanitize(char *dst, size_t cap, const char *src) {
    size_t n = 0;
    for (; src && *src && n + 1 < cap; src++) {
        char c = *src;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ||
            c == '_' || c == '-')
            dst[n++] = c;
    }
    dst[n] = 0;
}

/* Like sanitize, with what paths, D-Bus names and pane ids need. No quote, no
 * backslash, no control character: still nothing to escape. */
static void sanitize_path(char *dst, size_t cap, const char *src) {
    size_t n = 0;
    for (; src && *src && n + 1 < cap; src++) {
        unsigned char c = (unsigned char)*src;
        if (c > ' ' && c < 127 && c != '"' && c != '\\') dst[n++] = (char)c;
    }
    dst[n] = 0;
}

/* {"tmux":"…",…}: the variables terminals give the programs in their tabs. */
static void terminal_tab(char *out, size_t cap) {
    static const char *const vars[][2] = {
        {"tmux", "TMUX"},          {"tmuxPane", "TMUX_PANE"},       {"konsole", "KONSOLE_DBUS_SERVICE"},
        {"konsoleSession", "KONSOLE_DBUS_SESSION"},                  {"konsoleWindow", "KONSOLE_DBUS_WINDOW"},
        {"kitty", "KITTY_LISTEN_ON"}, {"kittyWindow", "KITTY_WINDOW_ID"}, {"wezterm", "WEZTERM_UNIX_SOCKET"},
        {"weztermPane", "WEZTERM_PANE"},
    };
    size_t n = (size_t)snprintf(out, cap, "{");
    for (size_t i = 0; i < sizeof vars / sizeof *vars; i++) {
        char value[256];
        sanitize_path(value, sizeof value, getenv(vars[i][1]));
        if (!*value || n + strlen(value) + 32 >= cap) continue;
        n += (size_t)snprintf(out + n, cap - n, "%s\"%s\":\"%s\"", n > 1 ? "," : "", vars[i][0], value);
    }
    snprintf(out + n, cap - n, "}");
}

/* The token of a session on another machine, whose events come through an SSH
 * tunnel: ~/.config/lumo/remote-token, written by the setup script. */
static void remote_token(char *out, size_t cap) {
    out[0] = 0;
    const char *home = home_dir();
    char path[1024], raw[128];
    if (!home) return;
    snprintf(path, sizeof path, "%s/.config/lumo/remote-token", home);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    size_t n = fread(raw, 1, sizeof raw - 1, f);
    fclose(f);
    raw[n] = 0;
    sanitize(out, cap, raw);
}

/* Sends header + payload. With wait_ms > 0, returns the app's reply (malloc'd). */
static char *talk(const char *agent, const char *event, const char *payload, size_t len, long wait_ms) {
    conn_t fd = connect_app();
    if (fd == NO_CONN) return NULL;
    char a[64], e[64], term[64], pids[256], tab[2560], host[128] = "", token[128], header[LUMO_MAX_HEADER];
    sanitize(a, sizeof a, agent);
    sanitize(e, sizeof e, event);
    sanitize(term, sizeof term, getenv("TERM_PROGRAM") ? getenv("TERM_PROGRAM") : getenv("TERM"));
    ancestors(pids, sizeof pids);
    terminal_tab(tab, sizeof tab);
    remote_token(token, sizeof token);
#ifndef _WIN32
    char name[128];
    if (*token && gethostname(name, sizeof name) == 0) {
        name[sizeof name - 1] = 0;
        sanitize(host, sizeof host, name);
    }
#endif
    int hn = snprintf(header, sizeof header,
                      "{\"agent\":\"%s\",\"event\":\"%s\",\"ppid\":%d,\"pids\":%s,\"term\":\"%s\",\"tab\":%s,"
                      "\"host\":\"%s\",\"token\":\"%s\",\"len\":%lu}\n",
                      a, e, parent_pid(), pids, term, tab, host, token, (unsigned long)len);
    long deadline = now_ms() + SEND_MS;
    char *reply = NULL;
    if (send_all(fd, header, (size_t)hn, deadline) == 0 && send_all(fd, payload, len, deadline) == 0) {
        if (wait_ms > 0) {
            /* Until the app shows a sign of life, only a short wait. */
            long until = now_ms() + (wait_ms < LUMO_ACK_MS ? wait_ms : LUMO_ACK_MS);
            const long last = now_ms() + wait_ms;
            size_t cap = 4096, n = 0;
            reply = malloc(cap);
            while (reply) {
                if (n + 1 == cap) {
                    char *grown = grow(reply, &cap, MAX_REPLY);
                    if (!grown) break;
                    reply = grown;
                }
                long r = recv_some(fd, reply + n, cap - n - 1, until);
                if (r <= 0) break;
                n += (size_t)r;
                until = last;
            }
            if (reply) {
                reply[n] = 0;
                if (n == 0) {
                    free(reply);
                    reply = NULL;
                }
            }
        }
    }
    close_conn(fd);
    return reply;
}

/* Runs the user's previous status line (saved by the app) with the same input. */
static void previous_statusline(const char *raw, size_t len) {
    const char *home = home_dir();
    if (!home) return;
    char path[1024];
    snprintf(path, sizeof path, "%s/.config/lumo/statusline-previous", home);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    size_t n = 0;
    char *cmd = read_stream(f, &n);
    fclose(f);
    if (!cmd) return;
    while (n && (cmd[n - 1] == '\n' || cmd[n - 1] == '\r' || cmd[n - 1] == ' ')) n--;
    if (n == 0) {
        free(cmd);
        return;
    }
    char *line = realloc(cmd, n + 1);
    if (!line) {
        free(cmd);
        return;
    }
    line[n] = 0;
    fflush(stdout);
    FILE *p = popen(line, "w");
    if (p) {
        fwrite(raw, 1, len, p);
        pclose(p);
    }
    free(line);
}

int main(int argc, char **argv) {
    const char *agent = "";
    const char *event = "";
    int statusline = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--statusline")) statusline = 1;
        else if (!strcmp(argv[i], "--agent") && i + 1 < argc) agent = argv[++i];
        else if (!*event) event = argv[i];
    }
#ifdef _WIN32
    /* Bytes in, bytes out: no \r\n translation of the JSON. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    size_t len = 0;
    char *raw = read_stream(stdin, &len);
    if (!raw) return 0;

    if (statusline) {
        /* The plan's limits, the context gauge, the cost, the model. */
        free(talk(agent, "StatusLine", raw, len, 0));
        previous_statusline(raw, len);
        free(raw);
        return 0;
    }

    /* A Stop may be answered with your next message for the session. */
    int waits = (!strcmp(event, "PermissionRequest") && (!*agent || !strcmp(agent, "codex"))) || (!strcmp(event, "Stop") && !*agent);
    char *reply = talk(agent, event, raw, len, waits ? DECISION_MS : 0);
    free(raw);
    const char *line = reply;
    while (line && *line == '\n') line++; /* the app's "I'm here" */
    if (line && *line == '{') {
        fputs(line, stdout);
        if (line[strlen(line) - 1] != '\n') fputc('\n', stdout);
    }
    free(reply);
    /* The decision must reach the agent even if something goes wrong on the way out. */
    fflush(stdout);
    return 0;
}
