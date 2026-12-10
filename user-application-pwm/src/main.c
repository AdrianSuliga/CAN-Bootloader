#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/can.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/reboot.h>

LOG_MODULE_REGISTER(Main, LOG_LEVEL_INF);

#define CAN_FRAME_BOOTLOADER_CTRL_ID SYSBUILD_CTRL_FRAME_ID
#define BOOTLOADER_COMMAND_START     0x0

// Artificial increase in user application size, used for testing
#define FLASH_PADDING_KB 1

__attribute__((used, retain, section(".rodata")))
const uint8_t flash_padding[FLASH_PADDING_KB * 1024] = {
    [0 ... (FLASH_PADDING_KB * 1024 - 1)] = 0xFF
};

static const struct pwm_dt_spec fading_led = PWM_DT_SPEC_GET(DT_NODELABEL(fading_led));
static const struct device *can1 = DEVICE_DT_GET(DT_CHOSEN(zephyr_canbus));

static volatile bool bootloader_flag = 0;

static int can_setup();

static void rx_callback(const struct device *dev, struct can_frame *frame, void *user_data) 
{
    if (frame->id != CAN_FRAME_BOOTLOADER_CTRL_ID) {
        return;
    }

    if (frame->dlc != 1) {
        return;
    }

    if (frame->data[0] != BOOTLOADER_COMMAND_START) {
        return;
    }

    bootloader_flag = 1;
}

int main()
{
    int ret;

    ret = can_setup();
    if (ret < 0) {
        LOG_ERR("CAN setup failed, error %d", ret);
        return ret;
    }

    uint32_t pulse = 0;
    uint32_t pulse_percentage = 0;
    bool is_increasing = true;

    while (1) {
        if (bootloader_flag) {
            sys_reboot(SYS_REBOOT_COLD);
        }

        pulse = (pulse_percentage * fading_led.period) / 100;
        pwm_set_pulse_dt(&fading_led, pulse);

        if (is_increasing) {
            pulse_percentage += 10;
            if (pulse_percentage >= 100) {
                is_increasing = false;
            }
        } else {
            pulse_percentage -= 10;
            if (pulse_percentage <= 0) {
                is_increasing = true;
            } 
        }
        
        k_sleep(K_MSEC(100));
    }

    return 0;
}

static int can_setup()
{
    if (!device_is_ready(can1)) {
        LOG_ERR("can1 not ready");
        return -1;
    }

    struct can_filter filter = {
        .id    = 0x0,
        .mask  = 0x0,
        .flags = 0x0
    };

    int ret = can_add_rx_filter(can1, &rx_callback, NULL, &filter);
    if (ret < 0) {
        LOG_ERR("Failed to set CAN filter, error %d", ret);
        return ret;
    }

    return can_start(can1);
}
