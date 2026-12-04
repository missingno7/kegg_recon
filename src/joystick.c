/* Poll both gameport sticks, calibrate their axes, and update directional input. */
#define primary_joystick_two_frames_ago player_one_joystick_two_frames_ago
#define secondary_joystick secondary_stick_state
#define secondary_joystick_three_frames_ago secondary_stick_three_frames_prior
#define primary_joystick_three_frames_ago player_one_joystick_three_frames_back
#define scan_code current_scan_code
#define JOYSTICK_GAMEPORT 0x201
#define JOYSTICK_PROBE_POLL_LIMIT 1000
#define JOYSTICK_MIN_AXIS_TICKS 0x20
#define GAMEPORT_START_AXIS_TIMERS 0xff
#define GAMEPORT_IDLE_SAMPLE 0xff
#define GAMEPORT_AXIS_STATUS_MASK 0x0f
#define GAMEPORT_BUTTON_STATUS_MASK 0xf0

enum GameportAxisStatus {
    GAMEPORT_PRIMARY_X = 0x01,
    GAMEPORT_PRIMARY_Y = 0x02,
    GAMEPORT_SECONDARY_X = 0x04,
    GAMEPORT_SECONDARY_Y = 0x08
};

enum JoystickInputFlag {
    JOYSTICK_LEFT = 0x01,
    JOYSTICK_RIGHT = 0x02,
    JOYSTICK_UP = 0x04,
    JOYSTICK_DOWN = 0x08,
    JOYSTICK_BUTTON_1 = 0x10,
    JOYSTICK_BUTTON_2 = 0x20
};

enum JoystickTimingSlot {
    JOY_X_CURRENT,
    JOY_Y_CURRENT,
    JOY_X_LEFT_THRESHOLD,
    JOY_X_RIGHT_THRESHOLD,
    JOY_Y_TOP_THRESHOLD,
    JOY_Y_BOTTOM_THRESHOLD,
    JOY_X_MINIMUM,
    JOY_X_CENTER,
    JOY_X_MAXIMUM,
    JOY_Y_MINIMUM,
    JOY_Y_CENTER,
    JOY_Y_MAXIMUM
};

union JoystickButtons {
    unsigned int word;
    unsigned char flags;
};
struct JoystickState {
    union JoystickButtons button_bits;
    short axis_timing[12];
};
struct JoystickState primary_joystick;
struct JoystickState secondary_joystick_two_frames_ago;
struct JoystickState secondary_joystick_three_frames_ago;
struct JoystickState secondary_joystick;
struct JoystickState primary_joystick_three_frames_ago;
struct JoystickState primary_joystick_one_frame_ago;
struct JoystickState secondary_joystick_one_frame_ago;
struct JoystickState primary_joystick_two_frames_ago;
/* Gameport detection and joystick calibration. */
extern int outp(int, int);
extern int inp(int);
extern void initialize_joystick_calibration(void);
extern void measure_joystick_axes(void);
extern void update_joystick_directions(void);
void poll_joystick_ports(void);
extern void _disable(void);
extern void _enable(void);
extern unsigned char scan_code;
extern unsigned char keyboard_scan_byte;
extern void poll_keyboard(void);
extern void recalculate_joystick_thresholds(void);
/* Joystick availability and axis timing limits. */
short joystick_available = 0;
int joystick_calibration_active = 0;
int joystick_max_axis_time = 0x3e8;
/* The PC gameport uses changing axis timing; an unchanged all-ones read means no stick. */
int detect_joystick(void) {
    unsigned char first_port_sample;
    unsigned char second_port_sample;
    int poll_attempt;
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
    for (poll_attempt = 0; poll_attempt < JOYSTICK_PROBE_POLL_LIMIT; poll_attempt++) {
        first_port_sample = (unsigned char)inp(JOYSTICK_GAMEPORT);
        if (first_port_sample == GAMEPORT_IDLE_SAMPLE) break;
    }
    for (poll_attempt = 0; poll_attempt < JOYSTICK_PROBE_POLL_LIMIT; poll_attempt++) {
        second_port_sample = (unsigned char)inp(JOYSTICK_GAMEPORT);
        if (second_port_sample != first_port_sample) break;
    }
    if (first_port_sample != second_port_sample || first_port_sample != GAMEPORT_IDLE_SAMPLE || second_port_sample != GAMEPORT_IDLE_SAMPLE) {
        initialize_joystick_calibration();
        if (primary_joystick.axis_timing[JOY_X_CURRENT] < JOYSTICK_MIN_AXIS_TICKS || primary_joystick.axis_timing[JOY_Y_CURRENT] < JOYSTICK_MIN_AXIS_TICKS) {
            joystick_available = 0;
            return joystick_available;
        }
        joystick_available = -1;
        return joystick_available;
    }
    joystick_available = 0;
    return joystick_available;
}

void poll_joystick_ports(void) {
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
    measure_joystick_axes();
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
    update_joystick_directions();
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
}

void measure_joystick_axes(void) {
    unsigned char axis_status;
    unsigned char pending_axis_mask;
    int elapsed_ticks;
    pending_axis_mask = GAMEPORT_AXIS_STATUS_MASK;
    elapsed_ticks = 0;
    _disable();
    do {
        axis_status = (unsigned char)(inp(JOYSTICK_GAMEPORT) & GAMEPORT_AXIS_STATUS_MASK);
        if (axis_status != pending_axis_mask) {
            axis_status ^= pending_axis_mask;
            if ((axis_status & GAMEPORT_PRIMARY_X) == GAMEPORT_PRIMARY_X) {
                pending_axis_mask ^= GAMEPORT_PRIMARY_X;
                primary_joystick.axis_timing[JOY_X_CURRENT] = elapsed_ticks;
            }
            else if (axis_status & GAMEPORT_PRIMARY_Y) {
                pending_axis_mask ^= GAMEPORT_PRIMARY_Y;
                primary_joystick.axis_timing[JOY_Y_CURRENT] = elapsed_ticks;
            }
            else if (axis_status & GAMEPORT_SECONDARY_X) {
                pending_axis_mask ^= GAMEPORT_SECONDARY_X;
                secondary_joystick.axis_timing[JOY_X_CURRENT] = elapsed_ticks;
            }
            else if (axis_status & GAMEPORT_SECONDARY_Y) {
                pending_axis_mask ^= GAMEPORT_SECONDARY_Y;
                secondary_joystick.axis_timing[JOY_Y_CURRENT] = elapsed_ticks;
            }
        }
        ++elapsed_ticks;
        if (elapsed_ticks > joystick_max_axis_time) {
            if (joystick_calibration_active != 0) break;
            if ((axis_status & GAMEPORT_PRIMARY_X) == GAMEPORT_PRIMARY_X) primary_joystick.axis_timing[JOY_X_CURRENT] = elapsed_ticks;
            else if (axis_status & GAMEPORT_PRIMARY_Y) primary_joystick.axis_timing[JOY_Y_CURRENT] = elapsed_ticks;
            else if (axis_status & GAMEPORT_SECONDARY_X) secondary_joystick.axis_timing[JOY_X_CURRENT] = elapsed_ticks;
            else if (axis_status & GAMEPORT_SECONDARY_Y) secondary_joystick.axis_timing[JOY_Y_CURRENT] = elapsed_ticks;
            pending_axis_mask = 0;
        }
    }
    while (pending_axis_mask != 0);
    _enable();
}

/* Shift input history, then combine calibrated axis thresholds with active-low buttons. */
void update_joystick_directions(void) {
    unsigned char gameport_button_bits;
    gameport_button_bits = (unsigned char)inp(JOYSTICK_GAMEPORT);
    primary_joystick_three_frames_ago.button_bits.word = primary_joystick_two_frames_ago.button_bits.word;
    secondary_joystick_three_frames_ago.button_bits.word = secondary_joystick_two_frames_ago.button_bits.word;
    primary_joystick_two_frames_ago.button_bits.word = primary_joystick_one_frame_ago.button_bits.word;
    secondary_joystick_two_frames_ago.button_bits.word = secondary_joystick_one_frame_ago.button_bits.word;
    primary_joystick_one_frame_ago.button_bits.word = primary_joystick.button_bits.word;
    secondary_joystick_one_frame_ago.button_bits.word = secondary_joystick.button_bits.word;
    secondary_joystick.button_bits.word = 0;
    primary_joystick.button_bits.word = secondary_joystick.button_bits.word;
    if (primary_joystick.axis_timing[JOY_X_CURRENT] < primary_joystick.axis_timing[JOY_X_LEFT_THRESHOLD]) primary_joystick.button_bits.flags |= JOYSTICK_LEFT;
    else if (primary_joystick.axis_timing[JOY_X_CURRENT] > primary_joystick.axis_timing[JOY_X_RIGHT_THRESHOLD]) primary_joystick.button_bits.flags |= JOYSTICK_RIGHT;
    if (primary_joystick.axis_timing[JOY_Y_CURRENT] < primary_joystick.axis_timing[JOY_Y_TOP_THRESHOLD]) primary_joystick.button_bits.flags |= JOYSTICK_UP;
    else if (primary_joystick.axis_timing[JOY_Y_CURRENT] > primary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD]) primary_joystick.button_bits.flags |= JOYSTICK_DOWN;
    if (secondary_joystick.axis_timing[JOY_X_CURRENT] < secondary_joystick.axis_timing[JOY_X_LEFT_THRESHOLD]) secondary_joystick.button_bits.flags |= JOYSTICK_LEFT;
    else if (secondary_joystick.axis_timing[JOY_X_CURRENT] > secondary_joystick.axis_timing[JOY_X_RIGHT_THRESHOLD]) secondary_joystick.button_bits.flags |= JOYSTICK_RIGHT;
    if (secondary_joystick.axis_timing[JOY_Y_CURRENT] < secondary_joystick.axis_timing[JOY_Y_TOP_THRESHOLD]) secondary_joystick.button_bits.flags |= JOYSTICK_UP;
    else if (secondary_joystick.axis_timing[JOY_Y_CURRENT] > secondary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD]) secondary_joystick.button_bits.flags |= JOYSTICK_DOWN;
    if (!(gameport_button_bits & JOYSTICK_BUTTON_1)) primary_joystick.button_bits.flags |= JOYSTICK_BUTTON_1;
    if (!(gameport_button_bits & JOYSTICK_BUTTON_2)) primary_joystick.button_bits.flags |= JOYSTICK_BUTTON_2;
    if (!(gameport_button_bits & (JOYSTICK_BUTTON_1 << 2))) secondary_joystick.button_bits.flags |= JOYSTICK_BUTTON_1;
    if (!(gameport_button_bits & (JOYSTICK_BUTTON_2 << 2))) secondary_joystick.button_bits.flags |= JOYSTICK_BUTTON_2;
}

void capture_joystick_center(void) {
    do {
        outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
    }
    while ((inp(JOYSTICK_GAMEPORT) & GAMEPORT_BUTTON_STATUS_MASK) != 0xf0);
    do {
        poll_joystick_ports();
        poll_keyboard();
    }
    while (scan_code == keyboard_scan_byte && (inp(JOYSTICK_GAMEPORT) & GAMEPORT_BUTTON_STATUS_MASK) == 0xf0);
    primary_joystick.axis_timing[JOY_X_CENTER] = primary_joystick.axis_timing[JOY_X_CURRENT];
    primary_joystick.axis_timing[JOY_Y_CENTER] = primary_joystick.axis_timing[JOY_Y_CURRENT];
    secondary_joystick.axis_timing[JOY_X_CENTER] = secondary_joystick.axis_timing[JOY_X_CURRENT];
    secondary_joystick.axis_timing[JOY_Y_CENTER] = secondary_joystick.axis_timing[JOY_Y_CURRENT];
    recalculate_joystick_thresholds();
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
}

void capture_joystick_minimums(void) {
    do {
        outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
    }
    while ((inp(JOYSTICK_GAMEPORT) & GAMEPORT_BUTTON_STATUS_MASK) != 0xf0);
    do {
        poll_joystick_ports();
        poll_keyboard();
    }
    while (scan_code == keyboard_scan_byte && (inp(JOYSTICK_GAMEPORT) & GAMEPORT_BUTTON_STATUS_MASK) == 0xf0);
    primary_joystick.axis_timing[JOY_X_MINIMUM] = primary_joystick.axis_timing[JOY_X_CURRENT];
    primary_joystick.axis_timing[JOY_Y_MINIMUM] = primary_joystick.axis_timing[JOY_Y_CURRENT];
    secondary_joystick.axis_timing[JOY_X_MINIMUM] = secondary_joystick.axis_timing[JOY_X_CURRENT];
    secondary_joystick.axis_timing[JOY_Y_MINIMUM] = secondary_joystick.axis_timing[JOY_Y_CURRENT];
    recalculate_joystick_thresholds();
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
}

void capture_joystick_maximums(void) {
    do {
        outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
    }
    while ((inp(JOYSTICK_GAMEPORT) & GAMEPORT_BUTTON_STATUS_MASK) != 0xf0);
    do {
        poll_joystick_ports();
        poll_keyboard();
    }
    while (scan_code == keyboard_scan_byte && (inp(JOYSTICK_GAMEPORT) & GAMEPORT_BUTTON_STATUS_MASK) == 0xf0);
    primary_joystick.axis_timing[JOY_X_MAXIMUM] = primary_joystick.axis_timing[JOY_X_CURRENT];
    primary_joystick.axis_timing[JOY_Y_MAXIMUM] = primary_joystick.axis_timing[JOY_Y_CURRENT];
    secondary_joystick.axis_timing[JOY_X_MAXIMUM] = secondary_joystick.axis_timing[JOY_X_CURRENT];
    secondary_joystick.axis_timing[JOY_Y_MAXIMUM] = secondary_joystick.axis_timing[JOY_Y_CURRENT];
    recalculate_joystick_thresholds();
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
}

void recalculate_joystick_thresholds(void) {
    primary_joystick.axis_timing[JOY_X_LEFT_THRESHOLD] = (primary_joystick.axis_timing[JOY_X_MINIMUM] + primary_joystick.axis_timing[JOY_X_CENTER]) >> 1;
    secondary_joystick.axis_timing[JOY_X_LEFT_THRESHOLD] = (secondary_joystick.axis_timing[JOY_X_MINIMUM] + secondary_joystick.axis_timing[JOY_X_CENTER]) >> 1;
    primary_joystick.axis_timing[JOY_X_RIGHT_THRESHOLD] = (primary_joystick.axis_timing[JOY_X_CENTER] + primary_joystick.axis_timing[JOY_X_MAXIMUM]) >> 1;
    secondary_joystick.axis_timing[JOY_X_RIGHT_THRESHOLD] = (secondary_joystick.axis_timing[JOY_X_CENTER] + secondary_joystick.axis_timing[JOY_X_MAXIMUM]) >> 1;
    primary_joystick.axis_timing[JOY_Y_TOP_THRESHOLD] = (primary_joystick.axis_timing[JOY_Y_MINIMUM] + primary_joystick.axis_timing[JOY_Y_CENTER]) >> 1;
    secondary_joystick.axis_timing[JOY_Y_TOP_THRESHOLD] = (secondary_joystick.axis_timing[JOY_Y_MINIMUM] + secondary_joystick.axis_timing[JOY_Y_CENTER]) >> 1;
    primary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD] = (primary_joystick.axis_timing[JOY_Y_CENTER] + primary_joystick.axis_timing[JOY_Y_MAXIMUM]) >> 1;
    secondary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD] = (secondary_joystick.axis_timing[JOY_Y_CENTER] + secondary_joystick.axis_timing[JOY_Y_MAXIMUM]) >> 1;
    joystick_max_axis_time = primary_joystick.axis_timing[JOY_X_RIGHT_THRESHOLD];
    if (primary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD] > joystick_max_axis_time) joystick_max_axis_time = primary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD];
    if (secondary_joystick.axis_timing[JOY_X_RIGHT_THRESHOLD] > joystick_max_axis_time) joystick_max_axis_time = secondary_joystick.axis_timing[JOY_X_RIGHT_THRESHOLD];
    if (secondary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD] > joystick_max_axis_time) joystick_max_axis_time = secondary_joystick.axis_timing[JOY_Y_BOTTOM_THRESHOLD];
}

/* Capture neutral X/Y samples, then seed min/max bounds around the center. */
void initialize_joystick_calibration(void) {
    primary_joystick.axis_timing[JOY_X_CURRENT] = 0;
    primary_joystick.axis_timing[JOY_Y_CURRENT] = 0;
    secondary_joystick.axis_timing[JOY_X_CURRENT] = 0;
    secondary_joystick.axis_timing[JOY_Y_CURRENT] = 0;
    joystick_calibration_active = 1;
    poll_joystick_ports();
    poll_joystick_ports();
    joystick_calibration_active = 0;
    primary_joystick.axis_timing[JOY_X_MINIMUM] = 0;
    primary_joystick.axis_timing[JOY_Y_MINIMUM] = 0;
    secondary_joystick.axis_timing[JOY_X_MINIMUM] = 0;
    secondary_joystick.axis_timing[JOY_Y_MINIMUM] = 0;
    primary_joystick.axis_timing[JOY_X_CENTER] = primary_joystick.axis_timing[JOY_X_CURRENT];
    primary_joystick.axis_timing[JOY_Y_CENTER] = primary_joystick.axis_timing[JOY_Y_CURRENT];
    secondary_joystick.axis_timing[JOY_X_CENTER] = secondary_joystick.axis_timing[JOY_X_CURRENT];
    secondary_joystick.axis_timing[JOY_Y_CENTER] = secondary_joystick.axis_timing[JOY_Y_CURRENT];
    primary_joystick.axis_timing[JOY_X_MAXIMUM] = primary_joystick.axis_timing[JOY_X_CURRENT] * 2;
    primary_joystick.axis_timing[JOY_Y_MAXIMUM] = primary_joystick.axis_timing[JOY_Y_CURRENT] * 2;
    secondary_joystick.axis_timing[JOY_X_MAXIMUM] = secondary_joystick.axis_timing[JOY_X_CURRENT] * 2;
    secondary_joystick.axis_timing[JOY_Y_MAXIMUM] = secondary_joystick.axis_timing[JOY_Y_CURRENT] * 2;
    recalculate_joystick_thresholds();
    outp(JOYSTICK_GAMEPORT, GAMEPORT_START_AXIS_TIMERS);
}
