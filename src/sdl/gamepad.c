#include <SDL3/SDL.h>

#include "gamepad.h"
#include "settings.h"
#include "input.h"

#include <stdio.h>
#include <string.h>

/* Same reorder Input_RemapKeysToActions applies to g_ControlKeyMappings. */
static const int32_t k_slot_to_action[SETTINGS_BINDING_COUNT] = {
    0, 1, 2, 3, 4, 6, 5, 8, 9, 7
};

#define ATG_PAD_BUTTON_BASE 1
#define ATG_PAD_AXIS_NEG_BASE 64
#define ATG_PAD_AXIS_POS_BASE 96

#define ATG_PAD_BUTTON(button) (ATG_PAD_BUTTON_BASE + (int32_t)(button))
#define ATG_PAD_AXIS_NEG(axis) (ATG_PAD_AXIS_NEG_BASE + (int32_t)(axis))
#define ATG_PAD_AXIS_POS(axis) (ATG_PAD_AXIS_POS_BASE + (int32_t)(axis))

#define MENU_KEY_ESCAPE 1
#define MENU_KEY_ENTER 28
#define MENU_KEY_UP 328
#define MENU_KEY_DOWN 336
#define MENU_KEY_LEFT 331
#define MENU_KEY_RIGHT 333

#define MENU_QUEUE_MAX 8

/* Fixed thresholds for menus and binding capture, as a share of full travel.
   They do not follow the gameplay deadzone, which may be 0%. An input must
   pass PRESS to count and fall below RELEASE before it can count again. */
#define AXIS_PERCENT(percent) (32767 * (percent) / 100)
#define MENU_STICK_PRESS AXIS_PERCENT(40)
#define MENU_STICK_RELEASE AXIS_PERCENT(25)
#define CAPTURE_PRESS AXIS_PERCENT(50)
#define CAPTURE_RELEASE AXIS_PERCENT(25)

/* No src/game header declares this. */
extern int32_t g_InputButtonHeldStates[SETTINGS_BINDING_COUNT];

typedef struct PadControl
{
    int32_t code;
    const char* token;
    const char* label;
} PadControl;

static const PadControl k_controls[] = {
    { ATG_PAD_AXIS_NEG(SDL_GAMEPAD_AXIS_LEFTX), "leftx-", "LSTICK L" },
    { ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_LEFTX), "leftx+", "LSTICK R" },
    { ATG_PAD_AXIS_NEG(SDL_GAMEPAD_AXIS_LEFTY), "lefty-", "LSTICK U" },
    { ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_LEFTY), "lefty+", "LSTICK D" },
    { ATG_PAD_AXIS_NEG(SDL_GAMEPAD_AXIS_RIGHTX), "rightx-", "RSTICK L" },
    { ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_RIGHTX), "rightx+", "RSTICK R" },
    { ATG_PAD_AXIS_NEG(SDL_GAMEPAD_AXIS_RIGHTY), "righty-", "RSTICK U" },
    { ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_RIGHTY), "righty+", "RSTICK D" },
    { ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_LEFT_TRIGGER), "ltrig", "LTRIG" },
    { ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER), "rtrig", "RTRIG" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_SOUTH), "south", "A" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_EAST), "east", "B" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_WEST), "west", "X" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_NORTH), "north", "Y" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_BACK), "back", "BACK" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_GUIDE), "guide", "GUIDE" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_START), "start", "START" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_LEFT_STICK), "l3", "L3" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_RIGHT_STICK), "r3", "R3" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER), "lb", "LB" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER), "rb", "RB" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_DPAD_UP), "dpup", "DPAD U" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_DPAD_DOWN), "dpdown", "DPAD D" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_DPAD_LEFT), "dpleft", "DPAD L" },
    { ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_DPAD_RIGHT), "dpright", "DPAD R" },
};

static const int32_t k_default_binding[SETTINGS_BINDING_COUNT] = {
    ATG_PAD_AXIS_NEG(SDL_GAMEPAD_AXIS_LEFTX),
    ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_LEFTX),
    ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER),
    ATG_PAD_AXIS_POS(SDL_GAMEPAD_AXIS_LEFT_TRIGGER),
    ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_SOUTH),
    ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_EAST),
    ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_WEST),
    ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER),
    ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER),
    ATG_PAD_BUTTON(SDL_GAMEPAD_BUTTON_NORTH),
};

typedef struct PadSample
{
    /* Scaled to -127..127 through the gameplay deadzone. */
    int32_t axis[SDL_GAMEPAD_AXIS_COUNT];
    /* Unscaled device values for the fixed menu and capture thresholds. */
    int32_t raw[SDL_GAMEPAD_AXIS_COUNT];
    bool button[SDL_GAMEPAD_BUTTON_COUNT];
    bool rawDrive;
    bool connected;
} PadSample;

static bool s_ready;
static SDL_Gamepad* s_pad;
static SDL_Joystick* s_joy;
static SDL_JoystickID s_padId;
static SDL_JoystickID s_joyId;

static bool s_capturing;
static bool s_captureIgnoreButton[SDL_GAMEPAD_BUTTON_COUNT];
static int32_t s_captureIgnoreAxis[SDL_GAMEPAD_AXIS_COUNT];

static bool s_prevButton[SDL_GAMEPAD_BUTTON_COUNT];
static int32_t s_stickLatchX;
static int32_t s_stickLatchY;
static int32_t s_menuQueue[MENU_QUEUE_MAX];
static int32_t s_menuCount;
static int32_t s_menuKeyTaken;

static int32_t s_padAnalog[4];
static bool s_padDown[SETTINGS_BINDING_COUNT];

static int32_t ScaleMagnitude(int32_t magnitude, int32_t deadzonePercent)
{
    int32_t deadzone;
    int32_t span;
    int32_t scaled;

    if (magnitude < 0)
        magnitude = -magnitude;
    if (magnitude > 32767)
        magnitude = 32767;
    if (deadzonePercent < 0)
        deadzonePercent = 0;
    if (deadzonePercent > 50)
        deadzonePercent = 50;
    deadzone = (32767 * deadzonePercent) / 100;
    if (magnitude <= deadzone)
        return 0;
    span = 32767 - deadzone;
    if (span < 1)
        span = 1;
    scaled = ((magnitude - deadzone) * 127) / span;
    if (scaled > 127)
        scaled = 127;
    return scaled;
}

static int32_t ScaleCentered(int32_t value, int32_t deadzonePercent)
{
    int32_t scaled = ScaleMagnitude(value, deadzonePercent);
    if (value < 0)
        return -scaled;
    return scaled;
}

static int32_t ScaleTrigger(int32_t value, int32_t deadzonePercent)
{
    if (value < 0)
        value = 0;
    return ScaleMagnitude(value, deadzonePercent);
}

/* -1, 0 or 1. Inside the release band the previous direction holds. */
static int32_t AxisDirection(int32_t raw, int32_t previous, int32_t press, int32_t release)
{
    int32_t magnitude = raw < 0 ? -raw : raw;
    int32_t dir = raw < 0 ? -1 : 1;

    if (magnitude >= press)
        return dir;
    if (magnitude >= release && previous == dir)
        return dir;
    return 0;
}

static int32_t ButtonIndex(int32_t code)
{
    int32_t index;

    if (code < ATG_PAD_BUTTON_BASE || code >= ATG_PAD_AXIS_NEG_BASE)
        return -1;
    index = code - ATG_PAD_BUTTON_BASE;
    if (index < 0 || index >= SDL_GAMEPAD_BUTTON_COUNT)
        return -1;
    return index;
}

static bool IsAxisCode(int32_t code)
{
    if (code >= ATG_PAD_AXIS_NEG_BASE && code < ATG_PAD_AXIS_NEG_BASE + SDL_GAMEPAD_AXIS_COUNT)
        return true;
    if (code >= ATG_PAD_AXIS_POS_BASE && code < ATG_PAD_AXIS_POS_BASE + SDL_GAMEPAD_AXIS_COUNT)
        return true;
    return false;
}

static int32_t AxisIndex(int32_t code)
{
    if (code >= ATG_PAD_AXIS_NEG_BASE && code < ATG_PAD_AXIS_NEG_BASE + SDL_GAMEPAD_AXIS_COUNT)
        return code - ATG_PAD_AXIS_NEG_BASE;
    if (code >= ATG_PAD_AXIS_POS_BASE && code < ATG_PAD_AXIS_POS_BASE + SDL_GAMEPAD_AXIS_COUNT)
        return code - ATG_PAD_AXIS_POS_BASE;
    return -1;
}

static int32_t Deflection(const PadSample* sample, int32_t code)
{
    int32_t axis;
    int32_t value;

    if (code >= ATG_PAD_AXIS_NEG_BASE && code < ATG_PAD_AXIS_NEG_BASE + SDL_GAMEPAD_AXIS_COUNT)
    {
        axis = code - ATG_PAD_AXIS_NEG_BASE;
        value = sample->axis[axis];
        return value < 0 ? -value : 0;
    }
    if (code >= ATG_PAD_AXIS_POS_BASE && code < ATG_PAD_AXIS_POS_BASE + SDL_GAMEPAD_AXIS_COUNT)
    {
        axis = code - ATG_PAD_AXIS_POS_BASE;
        value = sample->axis[axis];
        return value > 0 ? value : 0;
    }
    return 0;
}

static const PadControl* FindControl(int32_t code)
{
    int32_t i;
    int32_t count = (int32_t)(sizeof(k_controls) / sizeof(k_controls[0]));

    for (i = 0; i < count; ++i)
    {
        if (k_controls[i].code == code)
            return &k_controls[i];
    }
    return NULL;
}

int32_t AtgGamepad_DefaultBinding(int32_t slot)
{
    if (slot < 0 || slot >= SETTINGS_BINDING_COUNT)
        return 0;
    return k_default_binding[slot];
}

/* Decimal index below limit. -1 when there are no digits or it is too big.
   *rest is left on the first character after the digits. */
static int32_t ParseIndex(const char* text, int32_t limit, const char** rest)
{
    int32_t number = 0;
    int32_t used = 0;

    *rest = text;
    if (text[0] < '0' || text[0] > '9')
        return -1;
    while (text[used] >= '0' && text[used] <= '9')
    {
        number = number * 10 + (text[used] - '0');
        used++;
        if (number >= limit)
            return -1;
    }
    *rest = text + used;
    return number;
}

int32_t AtgGamepad_ParseBinding(const char* text)
{
    int32_t i;
    int32_t count;
    int32_t number;
    const char* rest;

    if (!text || !text[0])
        return -1;
    if (SDL_strcasecmp(text, "none") == 0)
        return 0;

    count = (int32_t)(sizeof(k_controls) / sizeof(k_controls[0]));
    for (i = 0; i < count; ++i)
    {
        if (SDL_strcasecmp(text, k_controls[i].token) == 0)
            return k_controls[i].code;
    }

    if (SDL_strncasecmp(text, "btn", 3) == 0)
    {
        number = ParseIndex(text + 3, SDL_GAMEPAD_BUTTON_COUNT, &rest);
        if (number < 0 || rest[0] != '\0')
            return -1;
        return ATG_PAD_BUTTON(number);
    }

    /* axis4-/axis5- stay valid: on a raw joystick those axes are centered. */
    if (SDL_strncasecmp(text, "axis", 4) == 0)
    {
        number = ParseIndex(text + 4, SDL_GAMEPAD_AXIS_COUNT, &rest);
        if (number < 0 || rest[0] == '\0' || rest[1] != '\0')
            return -1;
        if (rest[0] == '-')
            return ATG_PAD_AXIS_NEG(number);
        if (rest[0] == '+')
            return ATG_PAD_AXIS_POS(number);
    }

    return -1;
}

/* atg.ini token when label is false, menu text when it is true. */
static void FormatCode(int32_t code, char* dst, size_t dstLen, bool label)
{
    const PadControl* control;
    int32_t index;

    if (!dst || dstLen == 0)
        return;
    control = code != 0 ? FindControl(code) : NULL;
    if (control)
    {
        snprintf(dst, dstLen, "%s", label ? control->label : control->token);
        return;
    }
    index = ButtonIndex(code);
    if (index >= 0)
    {
        snprintf(dst, dstLen, label ? "BTN %d" : "btn%d", index);
        return;
    }
    index = AxisIndex(code);
    if (index >= 0)
    {
        snprintf(dst, dstLen, label ? "AXIS %d%c" : "axis%d%c", index,
            code < ATG_PAD_AXIS_POS_BASE ? '-' : '+');
        return;
    }
    snprintf(dst, dstLen, "%s", label ? "NONE" : "none");
}

void AtgGamepad_FormatToken(int32_t code, char* dst, size_t dstLen)
{
    FormatCode(code, dst, dstLen, false);
}

void AtgGamepad_FormatBinding(int32_t code, char* dst, size_t dstLen)
{
    FormatCode(code, dst, dstLen, true);
}

static void ClosePad(void)
{
    if (!s_pad)
        return;
    SDL_CloseGamepad(s_pad);
    s_pad = NULL;
    s_padId = 0;
}

static void CloseJoy(void)
{
    if (!s_joy)
        return;
    SDL_CloseJoystick(s_joy);
    s_joy = NULL;
    s_joyId = 0;
}

/* Closes a device that went away without a removal event reaching us. */
static bool DeviceOpen(void)
{
    if (s_pad && !SDL_GamepadConnected(s_pad))
        ClosePad();
    if (s_joy && !SDL_JoystickConnected(s_joy))
        CloseJoy();
    return s_pad || s_joy;
}

/* A device that connects later never takes over from one already in use. */
static void OpenGamepad(SDL_JoystickID id)
{
    SDL_Gamepad* pad;
    const char* name;

    if (!s_ready || DeviceOpen())
        return;
    pad = SDL_OpenGamepad(id);
    if (!pad)
    {
        printf("[gamepad] open failed: %s\n", SDL_GetError());
        return;
    }
    s_pad = pad;
    s_padId = id;
    name = SDL_GetGamepadName(s_pad);
    printf("[gamepad] %s\n", name ? name : "gamepad");
}

static void OpenJoystick(SDL_JoystickID id)
{
    SDL_Joystick* joy;
    const char* name;

    if (!s_ready || DeviceOpen())
        return;
    if (SDL_IsGamepad(id))
        return;
    joy = SDL_OpenJoystick(id);
    if (!joy)
    {
        printf("[gamepad] joystick open failed: %s\n", SDL_GetError());
        return;
    }
    s_joy = joy;
    s_joyId = id;
    name = SDL_GetJoystickName(s_joy);
    printf("[gamepad] joystick %s\n", name ? name : "unknown");
}

static void ScanDevices(void)
{
    int32_t count = 0;
    int32_t i;
    SDL_JoystickID* ids;

    if (!s_ready || DeviceOpen())
        return;

    ids = SDL_GetGamepads(&count);
    if (ids)
    {
        if (count > 0)
            OpenGamepad(ids[count - 1]);
        SDL_free(ids);
    }
    if (s_pad)
        return;

    count = 0;
    ids = SDL_GetJoysticks(&count);
    if (!ids)
        return;
    for (i = count - 1; i >= 0; --i)
    {
        if (!SDL_IsGamepad(ids[i]))
        {
            OpenJoystick(ids[i]);
            break;
        }
    }
    SDL_free(ids);
}

void AtgGamepad_Init(void)
{
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
    {
        printf("[gamepad] SDL_InitSubSystem failed: %s\n", SDL_GetError());
        return;
    }
    s_ready = true;
    ScanDevices();
}

void AtgGamepad_Shutdown(void)
{
    CloseJoy();
    ClosePad();
    if (s_ready)
    {
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        s_ready = false;
    }
}

void AtgGamepad_OnDevice(uint32_t eventType, uint32_t joystickId)
{
    SDL_JoystickID id = (SDL_JoystickID)joystickId;

    if (!s_ready)
        return;

    if (eventType == SDL_EVENT_GAMEPAD_ADDED)
    {
        OpenGamepad(id);
        return;
    }
    if (eventType == SDL_EVENT_GAMEPAD_REMOVED)
    {
        if (s_pad && s_padId == id)
        {
            ClosePad();
            ScanDevices();
        }
        return;
    }
    if (eventType == SDL_EVENT_JOYSTICK_ADDED)
    {
        if (!SDL_IsGamepad(id))
            OpenJoystick(id);
        return;
    }
    if (eventType == SDL_EVENT_JOYSTICK_REMOVED)
    {
        if (s_joy && s_joyId == id)
            CloseJoy();
        if (s_pad && s_padId == id)
            ClosePad();
        ScanDevices();
    }
}

static bool ReadSample(PadSample* sample)
{
    int32_t i;
    int32_t deadzone;
    int32_t axisCount;
    int32_t buttonCount;
    int32_t hatCount;

    memset(sample, 0, sizeof(*sample));
    if (!s_ready)
        return false;

    deadzone = Settings_GetGamepadDeadzone();
    if (s_pad)
    {
        sample->connected = true;
        for (i = 0; i < SDL_GAMEPAD_AXIS_COUNT; ++i)
        {
            int32_t raw = (int32_t)SDL_GetGamepadAxis(s_pad, (SDL_GamepadAxis)i);
            if (i == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || i == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
            {
                sample->raw[i] = raw < 0 ? 0 : raw;
                sample->axis[i] = ScaleTrigger(raw, deadzone);
            }
            else
            {
                sample->raw[i] = raw;
                sample->axis[i] = ScaleCentered(raw, deadzone);
            }
        }
        for (i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i)
            sample->button[i] = SDL_GetGamepadButton(s_pad, (SDL_GamepadButton)i);
        return true;
    }

    if (!s_joy)
        return false;

    sample->connected = true;
    sample->rawDrive = true;
    /* Raw joystick axes are generic. Even 4 and 5 are centered here: only
       an SDL gamepad mapping says which axes are triggers. */
    axisCount = SDL_GetNumJoystickAxes(s_joy);
    if (axisCount > SDL_GAMEPAD_AXIS_COUNT)
        axisCount = SDL_GAMEPAD_AXIS_COUNT;
    for (i = 0; i < axisCount; ++i)
    {
        sample->raw[i] = (int32_t)SDL_GetJoystickAxis(s_joy, i);
        sample->axis[i] = ScaleCentered(sample->raw[i], deadzone);
    }

    buttonCount = SDL_GetNumJoystickButtons(s_joy);
    if (buttonCount > SDL_GAMEPAD_BUTTON_COUNT)
        buttonCount = SDL_GAMEPAD_BUTTON_COUNT;
    for (i = 0; i < buttonCount; ++i)
        sample->button[i] = SDL_GetJoystickButton(s_joy, i);

    hatCount = SDL_GetNumJoystickHats(s_joy);
    if (hatCount > 0)
    {
        Uint8 hat = SDL_GetJoystickHat(s_joy, 0);
        if ((hat & SDL_HAT_UP) != 0)
            sample->button[SDL_GAMEPAD_BUTTON_DPAD_UP] = true;
        if ((hat & SDL_HAT_DOWN) != 0)
            sample->button[SDL_GAMEPAD_BUTTON_DPAD_DOWN] = true;
        if ((hat & SDL_HAT_LEFT) != 0)
            sample->button[SDL_GAMEPAD_BUTTON_DPAD_LEFT] = true;
        if ((hat & SDL_HAT_RIGHT) != 0)
            sample->button[SDL_GAMEPAD_BUTTON_DPAD_RIGHT] = true;
    }
    return true;
}

static void EnqueueMenuKey(int32_t key)
{
    if (s_capturing || key == 0)
        return;
    if (s_menuCount >= MENU_QUEUE_MAX)
        return;
    s_menuQueue[s_menuCount++] = key;
}

static void NoteStick(int32_t raw, int32_t* latch, int32_t negativeKey, int32_t positiveKey)
{
    int32_t dir = AxisDirection(raw, *latch, MENU_STICK_PRESS, MENU_STICK_RELEASE);

    if (dir == *latch)
        return;
    *latch = dir;
    if (dir != 0)
        EnqueueMenuKey(dir < 0 ? negativeKey : positiveKey);
}

static const int32_t k_menu_button[] = {
    SDL_GAMEPAD_BUTTON_DPAD_UP,
    SDL_GAMEPAD_BUTTON_DPAD_DOWN,
    SDL_GAMEPAD_BUTTON_DPAD_LEFT,
    SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
    SDL_GAMEPAD_BUTTON_SOUTH,
    SDL_GAMEPAD_BUTTON_EAST
};

static const int32_t k_menu_key[] = {
    MENU_KEY_UP,
    MENU_KEY_DOWN,
    MENU_KEY_LEFT,
    MENU_KEY_RIGHT,
    MENU_KEY_ENTER,
    MENU_KEY_ESCAPE
};

void AtgGamepad_PumpMenu(void)
{
    PadSample sample;
    int32_t i;
    int32_t count = (int32_t)(sizeof(k_menu_button) / sizeof(k_menu_button[0]));

    s_menuKeyTaken = 0;
    if (!ReadSample(&sample))
    {
        memset(s_prevButton, 0, sizeof(s_prevButton));
        s_stickLatchX = 0;
        s_stickLatchY = 0;
        return;
    }

    for (i = 0; i < count; ++i)
    {
        int32_t button = k_menu_button[i];
        if (sample.button[button] && !s_prevButton[button])
            EnqueueMenuKey(k_menu_key[i]);
    }

    NoteStick(sample.raw[SDL_GAMEPAD_AXIS_LEFTX], &s_stickLatchX, MENU_KEY_LEFT, MENU_KEY_RIGHT);
    NoteStick(sample.raw[SDL_GAMEPAD_AXIS_LEFTY], &s_stickLatchY, MENU_KEY_UP, MENU_KEY_DOWN);

    for (i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i)
        s_prevButton[i] = sample.button[i];
}

int32_t AtgGamepad_TakeMenuKey(void)
{
    int32_t key;
    int32_t i;

    if (s_menuCount <= 0)
        return 0;
    key = s_menuQueue[0];
    for (i = 1; i < s_menuCount; ++i)
        s_menuQueue[i - 1] = s_menuQueue[i];
    s_menuCount--;
    s_menuKeyTaken = key;
    return key;
}

bool AtgGamepad_IsMenuKeyFromPad(int32_t key)
{
    return key != 0 && key == s_menuKeyTaken;
}

bool AtgGamepad_CanBindSlot(int32_t slot)
{
    if (slot < 0 || slot >= SETTINGS_BINDING_COUNT)
        return false;
    /* AtgGamepad_Apply always steers and drives a raw joystick with its
       first stick, so a binding for those slots would do nothing. */
    if (!s_pad && s_joy && k_slot_to_action[slot] <= 3)
        return false;
    return true;
}

void AtgGamepad_BeginCapture(void)
{
    PadSample sample;
    int32_t i;

    s_capturing = true;
    s_menuCount = 0;
    memset(s_captureIgnoreButton, 0, sizeof(s_captureIgnoreButton));
    memset(s_captureIgnoreAxis, 0, sizeof(s_captureIgnoreAxis));
    if (!ReadSample(&sample))
        return;

    /* Whatever is already held has to be let go before it can bind. */
    for (i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i)
        s_captureIgnoreButton[i] = sample.button[i];
    for (i = 0; i < SDL_GAMEPAD_AXIS_COUNT; ++i)
        s_captureIgnoreAxis[i] = AxisDirection(sample.raw[i], 0, CAPTURE_RELEASE, CAPTURE_RELEASE);
}

void AtgGamepad_EndCapture(void)
{
    s_capturing = false;
    memset(s_captureIgnoreButton, 0, sizeof(s_captureIgnoreButton));
    memset(s_captureIgnoreAxis, 0, sizeof(s_captureIgnoreAxis));
}

int32_t AtgGamepad_PollCapture(void)
{
    PadSample sample;
    int32_t i;
    int32_t bestMag = 0;
    int32_t bestCode = 0;

    if (!s_capturing || !ReadSample(&sample))
        return 0;

    for (i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i)
    {
        if (!sample.button[i])
        {
            s_captureIgnoreButton[i] = false;
            continue;
        }
        if (!s_captureIgnoreButton[i])
            return ATG_PAD_BUTTON(i);
    }

    for (i = 0; i < SDL_GAMEPAD_AXIS_COUNT; ++i)
    {
        int32_t value = sample.raw[i];
        int32_t mag = value < 0 ? -value : value;
        int32_t sign = value < 0 ? -1 : 1;

        if (s_captureIgnoreAxis[i] != 0)
        {
            /* Held at the start: wait until it is back near the middle. */
            s_captureIgnoreAxis[i] = AxisDirection(value, s_captureIgnoreAxis[i],
                CAPTURE_RELEASE, CAPTURE_RELEASE);
            continue;
        }
        if (mag < CAPTURE_PRESS)
            continue;
        if (mag > bestMag)
        {
            bestMag = mag;
            bestCode = sign < 0 ? ATG_PAD_AXIS_NEG(i) : ATG_PAD_AXIS_POS(i);
        }
    }
    return bestCode;
}

static void ReleaseAnalog(int32_t action, uint32_t* packet)
{
    if (action < 0 || action > 3 || s_padAnalog[action] == 0)
        return;
    if (action <= 1)
    {
        if (g_InputButtonHeldStates[0] || g_InputButtonHeldStates[1])
            return;
    }
    else if (g_InputButtonHeldStates[action])
    {
        return;
    }
    s_padAnalog[action] = 0;
    InputPacket_ApplyAnalogAxis((uint32_t)action, 0, packet);
}

static void ApplyNonzero(int32_t action, int32_t deflection, uint32_t* packet)
{
    if (deflection > 127)
        deflection = 127;
    if (deflection <= 0)
        return;
    s_padAnalog[action] = deflection;
    InputPacket_ApplyAnalogAxis((uint32_t)action, deflection, packet);
}

static void DrivePair(int32_t negAction, int32_t negDef, int32_t posAction, int32_t posDef, uint32_t* packet)
{
    if (negDef <= 0)
        ReleaseAnalog(negAction, packet);
    if (posDef <= 0)
        ReleaseAnalog(posAction, packet);
    if (negDef > 0)
        ApplyNonzero(negAction, negDef, packet);
    if (posDef > 0)
        ApplyNonzero(posAction, posDef, packet);
}

static void ReleaseDigital(uint32_t* packet)
{
    int32_t action;

    for (action = 0; action < SETTINGS_BINDING_COUNT; ++action)
    {
        if (!s_padDown[action])
            continue;
        s_padDown[action] = false;
        if (!g_InputButtonHeldStates[action])
            InputPacket_ClearActionFlag((uint32_t)action, packet);
    }
}

static void ApplyDigital(const bool* owned, const bool* pressed, uint32_t* packet)
{
    int32_t action;

    for (action = 0; action < SETTINGS_BINDING_COUNT; ++action)
    {
        if (!owned[action])
        {
            if (s_padDown[action])
            {
                s_padDown[action] = false;
                if (!g_InputButtonHeldStates[action])
                    InputPacket_ClearActionFlag((uint32_t)action, packet);
            }
            continue;
        }
        if (pressed[action])
        {
            InputPacket_SetActionFlag((uint32_t)action, packet);
            s_padDown[action] = true;
        }
        else if (s_padDown[action])
        {
            s_padDown[action] = false;
            if (!g_InputButtonHeldStates[action])
                InputPacket_ClearActionFlag((uint32_t)action, packet);
        }
    }
}

void AtgGamepad_Apply(uint32_t* packet)
{
    PadSample sample;
    bool analogOwned[4];
    int32_t analogDef[4];
    bool digitalOwned[SETTINGS_BINDING_COUNT];
    bool digitalPressed[SETTINGS_BINDING_COUNT];
    int32_t slot;

    if (!packet)
        return;

    memset(analogOwned, 0, sizeof(analogOwned));
    memset(analogDef, 0, sizeof(analogDef));
    memset(digitalOwned, 0, sizeof(digitalOwned));
    memset(digitalPressed, 0, sizeof(digitalPressed));

    if (!ReadSample(&sample))
    {
        DrivePair(0, 0, 1, 0, packet);
        DrivePair(2, 0, 3, 0, packet);
        ReleaseDigital(packet);
        return;
    }

    for (slot = 0; slot < SETTINGS_BINDING_COUNT; ++slot)
    {
        int32_t code = Settings_GetPadBinding(slot);
        int32_t action = k_slot_to_action[slot];
        int32_t button;
        int32_t deflection;

        if (action < 0 || action >= SETTINGS_BINDING_COUNT)
            continue;
        if (sample.rawDrive && action <= 3)
            continue;

        button = ButtonIndex(code);
        if (button >= 0)
        {
            digitalOwned[action] = true;
            digitalPressed[action] = sample.button[button];
            continue;
        }
        if (!IsAxisCode(code))
            continue;

        deflection = Deflection(&sample, code);
        if (action <= 3)
        {
            analogOwned[action] = true;
            analogDef[action] = deflection;
        }
        else
        {
            digitalOwned[action] = true;
            digitalPressed[action] = deflection > 0;
        }
    }

    if (sample.rawDrive)
    {
        int32_t x = sample.axis[SDL_GAMEPAD_AXIS_LEFTX];
        int32_t y = sample.axis[SDL_GAMEPAD_AXIS_LEFTY];
        analogOwned[0] = true;
        analogOwned[1] = true;
        analogOwned[2] = true;
        analogOwned[3] = true;
        analogDef[0] = x < 0 ? -x : 0;
        analogDef[1] = x > 0 ? x : 0;
        analogDef[2] = y < 0 ? -y : 0;
        analogDef[3] = y > 0 ? y : 0;
    }

    DrivePair(0,
        analogOwned[0] ? analogDef[0] : 0,
        1,
        analogOwned[1] ? analogDef[1] : 0,
        packet);
    DrivePair(2,
        analogOwned[2] ? analogDef[2] : 0,
        3,
        analogOwned[3] ? analogDef[3] : 0,
        packet);
    ApplyDigital(digitalOwned, digitalPressed, packet);
}
