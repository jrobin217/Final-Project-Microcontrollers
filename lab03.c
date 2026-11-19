/*
 * Personal Occupancy Counter -- PHASE 5: Entry/exit FSM + onboard buttons
 * Working project: Occupancy_LCD_Test (copy of Lab 03; TI toolchain / periph)
 *
 * REPLACE ONLY the contents of lab03.c in the COPIED project.
 * Retain its original startup file, linker configuration, and periph library.
 *
 * Hardware (unchanged from the successful two-sensor test):
 * LCD: RS=PL0, E=PL1, D4..D7=PM0..PM3, RW=GND
 * Sensor 1: TRIG=PB4, ECHO=PB5 through 10k/10k divider
 * Sensor 2: TRIG=PB2, ECHO=PB3 through 10k/10k divider
 * Onboard SW1=PJ0, SW2=PJ1 (active-LOW, internal pull-ups)
 * D1: PN1 program-running indicator
 * Both sensors powered by 5 V, grounds shared with TM4C.
 *
 * Movement: sensor 1 then sensor 2 = entry; reverse = exit.
 * Default threshold: near <= 30 cm, clear >= 42 cm (adjust as needed).
 * Both sensors must clear before accepting another passage.
 * SW1 release: increase max; SW2 release: decrease max (minimum 1).
 * Hold SW1+SW2 together for about 1 second: reset max to 1.
 * The occupancy count is NEVER reset by the buttons.
 * This is a staged demonstration: it assumes separated detection zones and
 * relatively slow movement. Single-beam ultrasonics cannot perfectly detect
 * overlapping people or fast, simultaneous traffic.
 *
 * Like the existing sensor test, the ultrasonic time conversion assumes
 * initOsc() configures SYSTEM_CLOCK_HZ to 120 MHz. Verify osc.c if readings
 * seem significantly inaccurate. SysTick is used without interrupts.
 */

#include <stdint.h>
#include "osc.h" /* Existing class periph library: initOsc() */

#define REG32(address) (*((volatile uint32_t *)(address)))

#define SYSCTL_RCGCGPIO REG32(0x400FE608u)
#define SYSCTL_PRGPIO   REG32(0x400FEA08u)

/* GPIO AHB base addresses: B=0x40059000; L=0x40062000, M=0x40063000, N=0x40064000 */
#define GPIO_B_DATA  REG32(0x400593FCu)
#define GPIO_B_DIR   REG32(0x40059400u)
#define GPIO_B_AFSEL REG32(0x40059420u)
#define GPIO_B_DEN   REG32(0x4005951Cu)
#define GPIO_B_AMSEL REG32(0x40059528u)
#define GPIO_B_PCTL  REG32(0x4005952Cu)

/* Cortex-M4 SysTick timer: counts down using the CPU system clock. */
#define SYST_CTRL REG32(0xE000E010u)
#define SYST_LOAD REG32(0xE000E014u)
#define SYST_VAL  REG32(0xE000E018u)

/* VERIFY in your class's osc.c: often initOsc() selects 120 MHz.
   A different clock will change displayed distance measurements. */
#define SYSTEM_CLOCK_HZ (120000000u)
#define TICKS_PER_US (SYSTEM_CLOCK_HZ / 1000000u)
#define SYST_MASK (0x00FFFFFFu)
#define SENSOR1_TRIG (1u << 4) /* PB4, X11-5 */
#define SENSOR1_ECHO (1u << 5) /* PB5, X11-7, via 10k/10k divider */
#define SENSOR2_TRIG (1u << 2) /* PB2, X11-67 */
#define SENSOR2_ECHO (1u << 3) /* PB3, X11-69, via second divider */
#define SENSOR_TRIG_ALL (SENSOR1_TRIG | SENSOR2_TRIG)
#define SENSOR_ECHO_ALL (SENSOR1_ECHO | SENSOR2_ECHO)
#define SENSOR_ALL      (SENSOR_TRIG_ALL | SENSOR_ECHO_ALL)
#define GPIO_L_DATA  REG32(0x400623FCu)
#define GPIO_L_DIR   REG32(0x40062400u)
#define GPIO_L_AFSEL REG32(0x40062420u)
#define GPIO_L_DEN   REG32(0x4006251Cu)
#define GPIO_L_AMSEL REG32(0x40062528u)
#define GPIO_L_PCTL  REG32(0x4006252Cu)

#define GPIO_M_DATA  REG32(0x400633FCu)
#define GPIO_M_DIR   REG32(0x40063400u)
#define GPIO_M_AFSEL REG32(0x40063420u)
#define GPIO_M_DEN   REG32(0x4006351Cu)
#define GPIO_M_AMSEL REG32(0x40063528u)
#define GPIO_M_PCTL  REG32(0x4006352Cu)

#define GPIO_N_DATA  REG32(0x400643FCu)
#define GPIO_N_DIR   REG32(0x40064400u)
#define GPIO_N_DEN   REG32(0x4006451Cu)

/* Port J: onboard user switches SW1=PJ0, SW2=PJ1.
   Both buttons short their GPIO input to ground when pressed. */
#define GPIO_J_DATA  REG32(0x400603FCu)
#define GPIO_J_DIR   REG32(0x40060400u)
#define GPIO_J_AFSEL REG32(0x40060420u)
#define GPIO_J_PUR   REG32(0x40060510u)
#define GPIO_J_DEN   REG32(0x4006051Cu)
#define GPIO_J_AMSEL REG32(0x40060528u)
#define GPIO_J_PCTL  REG32(0x4006052Cu)
#define SW1_PIN (1u << 0)
#define SW2_PIN (1u << 1)
#define BUTTON_MASK (SW1_PIN | SW2_PIN)

#define RS_PIN (1u << 0) /* PL0 */
#define E_PIN  (1u << 1) /* PL1 */
#define LCD_CTRL (RS_PIN | E_PIN)
#define LCD_DATA_BITS 0x0Fu /* PM0..PM3 */
#define D1_PIN (1u << 1) /* PN1 */

/* Deliberately generous delays: safe across the class oscillator settings.
   They are not intended as precise calibrated millisecond delays. */
static void lcd_delay(unsigned int milliseconds)
{
    volatile uint32_t i;
    while (milliseconds-- != 0u) {
        for (i = 0u; i < 150000u; ++i) { }
    }
}

static uint32_t timer_now(void)
{
    return SYST_VAL & SYST_MASK;
}

/* For intervals shorter than one 24-bit SysTick rollover. */
static uint32_t ticks_since(uint32_t start)
{
    return (start - timer_now()) & SYST_MASK;
}

static void timer_delay_us(uint32_t microseconds)
{
    uint32_t start = timer_now();
    uint32_t ticks = microseconds * TICKS_PER_US;
    while (ticks_since(start) < ticks) { }
}

/* Configure PB4/PB2 as outputs and PB5/PB3 as inputs. */
static void sensors_init(void)
{
    const uint32_t gpio_b_clock = (1u << 1);
    SYSCTL_RCGCGPIO |= gpio_b_clock;
    while ((SYSCTL_PRGPIO & gpio_b_clock) == 0u) { }
    GPIO_B_AFSEL &= ~SENSOR_ALL;
    GPIO_B_AMSEL &= ~SENSOR_ALL;
    GPIO_B_PCTL &= ~0x00FFFF00u; /* PB2..PB5: GPIO mode, not I2C */
    GPIO_B_DATA &= ~SENSOR_TRIG_ALL;
    GPIO_B_DIR = (GPIO_B_DIR | SENSOR_TRIG_ALL) & ~SENSOR_ECHO_ALL;
    GPIO_B_DEN |= SENSOR_ALL;
}

/* Returns 1 for a complete Echo pulse, or 0 on timeout.
   Use only one sensor at a time to reduce ultrasonic crosstalk. */
static uint8_t sensor_read_cm(uint32_t trig_pin, uint32_t echo_pin,
                              uint16_t *cm_out)
{
    uint32_t start, pulse_ticks, microseconds, cm;
    const uint32_t max_ticks = 35000u * TICKS_PER_US;

    /* Wait for old Echo to return LOW before beginning another ping. */
    start = timer_now();
    while ((GPIO_B_DATA & echo_pin) != 0u) {
        if (ticks_since(start) > max_ticks) return 0u;
    }

    GPIO_B_DATA &= ~trig_pin;
    timer_delay_us(3u);
    GPIO_B_DATA |= trig_pin;
    timer_delay_us(12u);
    GPIO_B_DATA &= ~trig_pin;

    /* Wait for Echo HIGH. */
    start = timer_now();
    while ((GPIO_B_DATA & echo_pin) == 0u) {
        if (ticks_since(start) > max_ticks) return 0u;
    }

    /* Time Echo HIGH interval. */
    start = timer_now();
    while ((GPIO_B_DATA & echo_pin) != 0u) {
        if (ticks_since(start) > max_ticks) return 0u;
    }
    pulse_ticks = ticks_since(start);
    microseconds = (pulse_ticks + TICKS_PER_US / 2u) / TICKS_PER_US;
    cm = (microseconds + 29u) / 58u;
    if (cm > 999u) cm = 999u;
    *cm_out = (uint16_t)cm;
    return 1u;
}

static void lcd_gpio_init(void)
{
    const uint32_t clocks = (1u << 10) | (1u << 11) | (1u << 12);

    SYSCTL_RCGCGPIO |= clocks;  /* L, M, N */
    while ((SYSCTL_PRGPIO & clocks) != clocks) { }

    /* Control pins: ordinary digital outputs */
    GPIO_L_AFSEL &= ~LCD_CTRL;
    GPIO_L_AMSEL &= ~LCD_CTRL;
    GPIO_L_PCTL &= ~0x000000FFu;
    GPIO_L_DATA &= ~LCD_CTRL;
    GPIO_L_DIR |= LCD_CTRL;
    GPIO_L_DEN |= LCD_CTRL;

    /* Four parallel data pins: ordinary digital outputs */
    GPIO_M_AFSEL &= ~LCD_DATA_BITS;
    GPIO_M_AMSEL &= ~LCD_DATA_BITS;
    GPIO_M_PCTL &= ~0x0000FFFFu;
    GPIO_M_DATA &= ~LCD_DATA_BITS;
    GPIO_M_DIR |= LCD_DATA_BITS;
    GPIO_M_DEN |= LCD_DATA_BITS;

    /* Built-in D1 heartbeat (PN1) */
    GPIO_N_DATA &= ~D1_PIN;
    GPIO_N_DIR |= D1_PIN;
    GPIO_N_DEN |= D1_PIN;
}

static void lcd_send_nibble(uint8_t bits)
{
    GPIO_M_DATA = (GPIO_M_DATA & ~LCD_DATA_BITS) | (bits & LCD_DATA_BITS);
    timer_delay_us(5u); /* Data setup before Enable */
    GPIO_L_DATA |= E_PIN;
    timer_delay_us(5u); /* Enable pulse */
    GPIO_L_DATA &= ~E_PIN;
    timer_delay_us(5u);
}

static void lcd_send(uint8_t value, uint8_t is_character)
{
    if (is_character != 0u) {
        GPIO_L_DATA |= RS_PIN;
    } else {
        GPIO_L_DATA &= ~RS_PIN;
    }
    lcd_send_nibble((uint8_t)(value >> 4));
    lcd_send_nibble(value);
    timer_delay_us(80u); /* Typical LCD instructions finish in < 80 us */
}

static void lcd_command(uint8_t cmd)
{
    lcd_send(cmd, 0u);
    if (cmd == 0x01u || cmd == 0x02u) {
        timer_delay_us(2200u); /* Clear/home needs longer */
    }
}

static void lcd_character(char ch)
{
    lcd_send((uint8_t)ch, 1u);
}

static void lcd_string(const char *text)
{
    while (*text != '\0') {
        lcd_character(*text++);
    }
}

static void lcd_init(void)
{
    lcd_delay(50u);
    GPIO_L_DATA &= ~LCD_CTRL;

    /* HD44780 wake-up sequence, before entering 4-bit mode */
    lcd_send_nibble(0x03u);
    lcd_delay(5u);
    lcd_send_nibble(0x03u);
    lcd_delay(5u);
    lcd_send_nibble(0x03u);
    lcd_delay(2u);
    lcd_send_nibble(0x02u);

    lcd_command(0x28u); /* 4-bit, two display lines */
    lcd_command(0x08u); /* Display off during setup */
    lcd_command(0x01u); /* Clear display */
    lcd_command(0x06u); /* Entry mode */
    lcd_command(0x0Cu); /* Display on, cursor off */
}

/* Configure the two onboard active-low buttons with internal pull-ups. */
static void buttons_init(void)
{
    const uint32_t port_j_clock = (1u << 8);
    SYSCTL_RCGCGPIO |= port_j_clock;
    while ((SYSCTL_PRGPIO & port_j_clock) == 0u) { }

    GPIO_J_AFSEL &= ~BUTTON_MASK;
    GPIO_J_AMSEL &= ~BUTTON_MASK;
    GPIO_J_PCTL &= ~0x000000FFu;
    GPIO_J_DIR &= ~BUTTON_MASK; /* Inputs */
    GPIO_J_PUR |= BUTTON_MASK;  /* Released = logic HIGH */
    GPIO_J_DEN |= BUTTON_MASK;
}

/* Sampled once per full two-sensor measurement loop (~120+ ms). */
#define BUTTON_DEBOUNCE_SAMPLES (2u)
#define BOTH_RESET_HOLD_SAMPLES (8u)
#define MAXIMUM_ALLOWED (9999u)

typedef struct {
    uint8_t previous_raw;
    uint8_t stable;
    uint8_t same_samples;
    uint8_t both_seen;
    uint8_t both_hold_samples;
    uint8_t reset_fired;
} ButtonFilter;

/* An ordinary single-button action happens on release, so pressing
   SW1 then SW2 cannot accidentally adjust the limit before a combo hold.
   Output is updated at most once for each complete press/release. */
static void buttons_step(ButtonFilter *b, uint32_t *maximum)
{
    uint8_t raw = (uint8_t)((~GPIO_J_DATA) & BUTTON_MASK);

    if (raw == b->previous_raw) {
        if (b->same_samples < 255u) ++b->same_samples;
    } else {
        b->previous_raw = raw;
        b->same_samples = 1u;
    }

    if (b->same_samples >= BUTTON_DEBOUNCE_SAMPLES &&
        b->stable != raw) {
        uint8_t old_stable = b->stable;
        b->stable = raw;

        if (raw == BUTTON_MASK || old_stable == BUTTON_MASK) {
            b->both_seen = 1u;
        }

        if (raw == BUTTON_MASK) {
            b->both_hold_samples = 0u;
            b->reset_fired = 0u;
        } else if (raw == 0u) { /* Both released */
            if (b->both_seen == 0u) {
                if (old_stable == SW1_PIN && *maximum < MAXIMUM_ALLOWED) {
                    ++(*maximum);
                } else if (old_stable == SW2_PIN && *maximum > 1u) {
                    --(*maximum);
                }
            }
            b->both_seen = 0u;
            b->both_hold_samples = 0u;
            b->reset_fired = 0u;
        }
    }

    if (b->stable == BUTTON_MASK && raw == BUTTON_MASK &&
        b->reset_fired == 0u) {
        if (++b->both_hold_samples >= BOTH_RESET_HOLD_SAMPLES) {
            *maximum = 1u;
            b->reset_fired = 1u;
        }
    }
}

/* Two consecutive samples required to change presence. The small gap
   between 'near' and 'far' thresholds prevents noisy rapid transitions. */
#define NEAR_THRESHOLD_CM (30u)
#define CLEAR_THRESHOLD_CM (42u)
#define CONFIRM_SAMPLES (2u)
/* One complete loop is at least 120ms (two 60ms quiet periods), plus echo time.
   The timeout is in loop passes rather than precise seconds. */
#define SEQUENCE_TIMEOUT_LOOPS (12u)

typedef enum {
    ST_IDLE = 0,
    ST_WAIT_SENSOR2,
    ST_WAIT_SENSOR1,
    ST_WAIT_CLEAR
} CounterState;

typedef struct {
    uint8_t present;
    uint8_t near_hits;
    uint8_t clear_hits;
} PresenceFilter;

static void update_presence(PresenceFilter *p, uint8_t valid, uint16_t cm)
{
    if (p->present == 0u) {
        if (valid != 0u && cm >= 2u && cm <= NEAR_THRESHOLD_CM) {
            if (++p->near_hits >= CONFIRM_SAMPLES) {
                p->present = 1u;
                p->near_hits = 0u;
                p->clear_hits = 0u;
            }
        } else {
            p->near_hits = 0u;
        }
    } else {
        /* Two out-of-range/invalid readings are treated as object cleared. */
        if (valid == 0u || cm >= CLEAR_THRESHOLD_CM) {
            if (++p->clear_hits >= CONFIRM_SAMPLES) {
                p->present = 0u;
                p->near_hits = 0u;
                p->clear_hits = 0u;
            }
        } else {
            p->clear_hits = 0u;
        }
    }
}

/* Count event uses the order in which the two presence signals become active. */
static void counter_step(CounterState *state, uint8_t *age,
                         uint32_t *occupancy, uint8_t s1, uint8_t s2)
{
    switch (*state) {
    case ST_IDLE:
        *age = 0u;
        if (s1 != 0u && s2 == 0u) {
            *state = ST_WAIT_SENSOR2;
        } else if (s2 != 0u && s1 == 0u) {
            *state = ST_WAIT_SENSOR1;
        } else if (s1 != 0u && s2 != 0u) {
            /* Both detected together: no trustworthy direction. */
            *state = ST_WAIT_CLEAR;
        }
        break;

    case ST_WAIT_SENSOR2:
        if (s2 != 0u) {
            if (*occupancy < 0xFFFFFFFFu) ++(*occupancy);
            *state = ST_WAIT_CLEAR;
        } else if (++(*age) >= SEQUENCE_TIMEOUT_LOOPS) {
            *state = ST_WAIT_CLEAR;
        }
        break;

    case ST_WAIT_SENSOR1:
        if (s1 != 0u) {
            if (*occupancy > 0u) --(*occupancy);
            *state = ST_WAIT_CLEAR;
        } else if (++(*age) >= SEQUENCE_TIMEOUT_LOOPS) {
            *state = ST_WAIT_CLEAR;
        }
        break;

    case ST_WAIT_CLEAR:
    default:
        if (s1 == 0u && s2 == 0u) {
            *state = ST_IDLE;
            *age = 0u;
        }
        break;
    }
}

/* Both LCD rows are exactly 16 characters, so stale text is cleared.
   4 digits allow occupancy and maximum values 0000 through 9999. */
static void lcd_show_count(uint32_t occupancy, uint32_t maximum)
{
    char first[17]  = "OCCUPANCY: 0000 ";
    char second[17] = "MAX: 0001  SPACE";
    uint32_t shown_count = (occupancy > 9999u) ? 9999u : occupancy;
    uint32_t shown_max = maximum;
    uint8_t i;
    const char *status = (occupancy >= maximum) ? "FULL " : "SPACE";

    first[11] = (char)('0' + (shown_count / 1000u) % 10u);
    first[12] = (char)('0' + (shown_count / 100u) % 10u);
    first[13] = (char)('0' + (shown_count / 10u) % 10u);
    first[14] = (char)('0' + shown_count % 10u);

    second[5] = (char)('0' + (shown_max / 1000u) % 10u);
    second[6] = (char)('0' + (shown_max / 100u) % 10u);
    second[7] = (char)('0' + (shown_max / 10u) % 10u);
    second[8] = (char)('0' + shown_max % 10u);
    for (i = 0u; i < 5u; ++i) second[11u + i] = status[i];

    lcd_command(0x80u);
    lcd_string(first);
    lcd_command(0xC0u);
    lcd_string(second);
}

int main(void)
{
    uint16_t cm1 = 0u, cm2 = 0u;
    uint8_t ok1, ok2;
    uint8_t age = 0u;
    uint32_t occupancy = 0u;
    uint32_t maximum = 1u;
    uint32_t last_count = 0xFFFFFFFFu;
    uint32_t last_max = 0xFFFFFFFFu;

    PresenceFilter s1 = { 0u, 0u, 0u };
    PresenceFilter s2 = { 0u, 0u, 0u };
    ButtonFilter buttons = { 0u, 0u, 0u, 0u, 0u, 0u };
    CounterState state = ST_IDLE;

    initOsc(); /* Your working Lab 03 oscillator configuration */
    SYST_CTRL = 0u;
    SYST_LOAD = SYST_MASK;
    SYST_VAL = 0u;
    SYST_CTRL = 0x05u; /* SysTick running, processor clock, no interrupt */

    lcd_gpio_init();
    sensors_init();
    buttons_init();
    lcd_init();

    while (1) {
        /* Keep the proven, sequential sensor measurements unchanged. */
        ok1 = sensor_read_cm(SENSOR1_TRIG, SENSOR1_ECHO, &cm1);
        update_presence(&s1, ok1, cm1);
        timer_delay_us(60000u);

        ok2 = sensor_read_cm(SENSOR2_TRIG, SENSOR2_ECHO, &cm2);
        update_presence(&s2, ok2, cm2);
        timer_delay_us(60000u);

        counter_step(&state, &age, &occupancy, s1.present, s2.present);
        buttons_step(&buttons, &maximum);

        /* Refresh only when the count or limit changes. */
        if (occupancy != last_count || maximum != last_max) {
            lcd_show_count(occupancy, maximum);
            last_count = occupancy;
            last_max = maximum;
        }
        GPIO_N_DATA ^= D1_PIN; /* Onboard D1 heartbeat */
    }
}
