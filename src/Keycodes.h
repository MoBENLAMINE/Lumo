#pragma once

// The Linux evdev key codes Lumo names keys by. Windows has no such header,
// so the few Lumo uses are spelled out (same values as linux/input-event-codes.h).
#ifdef __linux__
#include <linux/input-event-codes.h>
#else
#define KEY_ESC 1
#define KEY_LEFTCTRL 29
#define KEY_A 30
#define KEY_LEFTSHIFT 42
#define KEY_C 46
#define KEY_V 47
#define KEY_RIGHTCTRL 97
#endif
