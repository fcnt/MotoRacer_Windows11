#include "winapi-min.h"

// The game polls WinMM joystick 0. Expose the first available XInput pad there.
typedef struct {
    DWORD packet;
    unsigned short buttons;
    BYTE left_trigger, right_trigger;
    short left_x, left_y, right_x, right_y;
} PadState;

typedef struct {
    DWORD size, flags, x, y, z, r, u, v, buttons, button_number, pov;
    DWORD reserved[2];
} JoyPosition;

typedef struct {
    unsigned short manufacturer, product;
    char name[32];
    unsigned int x_min, x_max, y_min, y_max, z_min, z_max;
    unsigned int button_count, min_period, max_period;
    unsigned int r_min, r_max, u_min, u_max, v_min, v_max;
    unsigned int capabilities, max_axes, axes, max_buttons;
    char registry_key[32], oem_name[260];
} JoyCaps;

_Static_assert(sizeof(PadState) == 16, "XINPUT_STATE layout");
_Static_assert(sizeof(JoyPosition) == 52, "JOYINFOEX layout");
_Static_assert(sizeof(JoyCaps) == 404, "JOYCAPSA layout");

IMPORT DWORD WINAPI XInputGetState(DWORD index, PadState *state);
IMPORT unsigned int WINAPI joyGetNumDevs(void);
IMPORT unsigned int WINAPI joyGetDevCapsA(unsigned int id, JoyCaps *caps, unsigned int size);
IMPORT unsigned int WINAPI joyGetPosEx(unsigned int id, JoyPosition *position);

enum {
    PAD_COUNT = 4,
    PAD_UNASSIGNED = -1,
    JOYERR_PARMS = 165,
    AXIS_CENTER = 32768,
    AXIS_MAX = 65535,
    STICK_DEAD_ZONE = 7849,
    TRIGGER_DEAD_ZONE = 30,
    DPAD_UP = 1, DPAD_DOWN = 2, DPAD_LEFT = 4, DPAD_RIGHT = 8,
    BUTTON_COUNT = 10
};

static int active_pad = PAD_UNASSIGNED;

static int poll_pad(PadState *state)
{
    if (active_pad != PAD_UNASSIGNED && !XInputGetState(active_pad, state))
        return 1;
    for (int pad = 0; pad < PAD_COUNT; ++pad) {
        if (pad != active_pad && !XInputGetState(pad, state)) {
            active_pad = pad;
            return 1;
        }
    }
    return 0;
}

static unsigned int axis(int value)
{
    if (value > STICK_DEAD_ZONE)
        return AXIS_CENTER + (value - STICK_DEAD_ZONE) * 32767 / (32767 - STICK_DEAD_ZONE);
    if (value < -STICK_DEAD_ZONE)
        return AXIS_CENTER + (value + STICK_DEAD_ZONE) * 32768 / (32768 - STICK_DEAD_ZONE);
    return AXIS_CENTER;
}

unsigned int WINAPI MotoJoyCount(void)
{
    PadState state;
    unsigned int count = joyGetNumDevs();
    if (count) return count;
    return (poll_pad(&state) || active_pad != PAD_UNASSIGNED) ? 1 : 0;
}

unsigned int WINAPI MotoJoyCaps(unsigned int id, JoyCaps *caps, unsigned int size)
{
    PadState state;
    if (id != 0 || (!poll_pad(&state) && active_pad == PAD_UNASSIGNED))
        return joyGetDevCapsA(id, caps, size);
    if (!caps || !size) return JOYERR_PARMS;

    static const JoyCaps xinput_caps = {
        .name = "XInput Gamepad",
        .x_max = AXIS_MAX,
        .y_max = AXIS_MAX,
        .button_count = BUTTON_COUNT,
        .min_period = 1,
        .max_period = 1000,
        .max_axes = 2,
        .axes = 2,
        .max_buttons = BUTTON_COUNT
    };
    unsigned int length = size < sizeof(xinput_caps) ? size : sizeof(xinput_caps);
    for (unsigned int i = 0; i < length; ++i)
        ((BYTE *)caps)[i] = ((const BYTE *)&xinput_caps)[i];
    return 0;
}

unsigned int WINAPI MotoJoyPosition(unsigned int id, JoyPosition *position)
{
    PadState state;
    if (id != 0) return joyGetPosEx(id, position);
    const int connected = poll_pad(&state);
    if (!connected && active_pad == PAD_UNASSIGNED)
        return joyGetPosEx(id, position);
    if (!position || position->size != sizeof(*position)) return JOYERR_PARMS;

    // Release the controls on disconnect and keep polling this joystick for reconnection.
    unsigned int x = AXIS_CENTER, y = AXIS_CENTER, buttons = 0;
    if (connected) {
        unsigned int directions = state.buttons & 0xf;
        int horizontal = !!(directions & DPAD_RIGHT) - !!(directions & DPAD_LEFT);
        int vertical = !!(directions & DPAD_DOWN) - !!(directions & DPAD_UP);
        x = horizontal ? (horizontal > 0 ? AXIS_MAX : 0) : axis(state.left_x);

        // WinMM's Y axis points down, opposite to the XInput stick.
        int stick_y = state.left_y == -32768 ? 32767 : -state.left_y;
        y = vertical ? (vertical > 0 ? AXIS_MAX : 0) : axis(stick_y);

        // The game's default acceleration and brake bindings are buttons 1 and 2.
        // Button 1 also confirms menu selections.
        buttons = ((state.buttons >> 12) & 0x0f) | ((state.buttons >> 4) & 0x30)
                | (state.buttons & 0xc0) | ((state.buttons & 0x30) << 4);
        if (state.right_trigger > TRIGGER_DEAD_ZONE) buttons |= 1;
        if (state.left_trigger > TRIGGER_DEAD_ZONE) buttons |= 2;
    }
    position->x = x;
    position->y = y;
    position->z = position->r = position->u = position->v = AXIS_CENTER;
    position->buttons = buttons;
    position->button_number = buttons ? (unsigned int)__builtin_ctz(buttons) + 1 : 0;
    position->pov = 0xffff;
    position->reserved[0] = position->reserved[1] = 0;
    return 0;
}
