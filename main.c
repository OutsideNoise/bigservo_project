#include <stdbool.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "pico/error.h"
#include "pico/stdlib.h"

#define SERVO_GPIO 7
#define SERVO_CENTER_US 1500
#define SERVO_MIN_US 500
#define SERVO_MAX_US 2500
#define SERVO_PERIOD_US 20000
#define SERVO_STEP_US 10
#define SERVO_STEP_INTERVAL_US 26667

#define RANGE_STEP_DEGREES 5
#define RANGE_MAX_DEGREES 60
#define RANGE_DEFAULT_DEGREES 15

static int range_degrees = RANGE_DEFAULT_DEGREES;
static int current_pulse_us = SERVO_CENTER_US;
static int direction = 1;
static bool sweep_stopped = false;

static int range_to_pulse_offset(int degrees) {
    return (degrees * (SERVO_MAX_US - SERVO_MIN_US)) / 180;
}

static void set_servo_pulse(uint gpio, uint16_t pulse_us) {
    pwm_set_gpio_level(gpio, pulse_us);
}

static void print_help(void) {
    printf("Commands:\n");
    printf("  +  Increase sweep range by %d deg\n", RANGE_STEP_DEGREES);
    printf("  -  Decrease sweep range by %d deg\n", RANGE_STEP_DEGREES);
    printf("  s  Stop sweeping and hold the current position\n");
    printf("  r  Start or resume sweeping\n");
    printf("  ?  Print all command syntax\n");
    printf("  h  Print all command syntax\n");
}

static void handle_command(int command) {
    if (command == '+') {
        if (range_degrees < RANGE_MAX_DEGREES) {
            range_degrees += RANGE_STEP_DEGREES;
            if (range_degrees > RANGE_MAX_DEGREES) {
                range_degrees = RANGE_MAX_DEGREES;
            }
        }
        printf("Sweep range: +/- %d deg\n", range_degrees);
    } else if (command == '-') {
        if (range_degrees > 0) {
            range_degrees -= RANGE_STEP_DEGREES;
            if (range_degrees < 0) {
                range_degrees = 0;
            }
        }
        printf("Sweep range: +/- %d deg\n", range_degrees);
    } else if (command == 's' || command == 'S') {
        sweep_stopped = true;
        printf("Sweep stopped; holding position at %d us\n", current_pulse_us);
    } else if (command == 'r' || command == 'R') {
        sweep_stopped = false;
        printf("Sweep started/resumed\n");
    } else if (command == 'h' || command == 'H' || command == '?') {
        print_help();
    }
}

static void update_sweep(void) {
    int pulse_offset = range_to_pulse_offset(range_degrees);
    int target_pulse_us = SERVO_CENTER_US + direction * pulse_offset;

    if (current_pulse_us < target_pulse_us) {
        current_pulse_us += SERVO_STEP_US;
        if (current_pulse_us >= target_pulse_us) {
            current_pulse_us = target_pulse_us;
            direction = -1;
        }
    } else if (current_pulse_us > target_pulse_us) {
        current_pulse_us -= SERVO_STEP_US;
        if (current_pulse_us <= target_pulse_us) {
            current_pulse_us = target_pulse_us;
            direction = 1;
        }
    } else {
        direction = -direction;
    }

    if (current_pulse_us < SERVO_MIN_US) {
        current_pulse_us = SERVO_MIN_US;
    } else if (current_pulse_us > SERVO_MAX_US) {
        current_pulse_us = SERVO_MAX_US;
    }

    set_servo_pulse(SERVO_GPIO, (uint16_t)current_pulse_us);
    int position_degrees =
        ((current_pulse_us - SERVO_CENTER_US) * 90) /
        ((SERVO_MAX_US - SERVO_MIN_US) / 2);
    printf("Position: %+d deg | sweep range: +/- %d deg\n",
           position_degrees, range_degrees);
}

int main(void) {
    stdio_init_all();

    gpio_set_function(SERVO_GPIO, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(SERVO_GPIO);

    // At 125 MHz, divide to 1 MHz so one PWM count is one microsecond.
    pwm_set_clkdiv(slice_num, (float)clock_get_hz(clk_sys) / 1000000.0f);
    pwm_set_wrap(slice_num, SERVO_PERIOD_US - 1);
    set_servo_pulse(SERVO_GPIO, SERVO_CENTER_US);
    pwm_set_enabled(slice_num, true);

    printf("Servo sweep started on GPIO %d. Range: +/- %d deg\n",
           SERVO_GPIO, range_degrees);
    print_help();

    absolute_time_t next_step = make_timeout_time_us(SERVO_STEP_INTERVAL_US);
    while (true) {
        int command = getchar_timeout_us(0);
        if (command != PICO_ERROR_TIMEOUT) {
            handle_command(command);
        }

        if (absolute_time_diff_us(get_absolute_time(), next_step) <= 0) {
            if (!sweep_stopped) {
                update_sweep();
            }
            next_step = delayed_by_us(next_step, SERVO_STEP_INTERVAL_US);
        }

        tight_loop_contents();
    }
}
