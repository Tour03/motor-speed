#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"

#define ENA_GPIO    18   // PWM pin for motor speed
#define IN1_GPIO    19   // Direction pin 1
#define IN2_GPIO    21   // Direction pin 2

static const char *TAG = "MOTOR_L298N";

void app_main(void)
{
    // Configure direction pins
    gpio_reset_pin(IN1_GPIO);
    gpio_reset_pin(IN2_GPIO);
    gpio_set_direction(IN1_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(IN2_GPIO, GPIO_MODE_OUTPUT);

    // Configure PWM (LEDC) for motor
    ledc_timer_config_t led_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&led_timer);

    ledc_channel_config_t motor_channel = {
        .gpio_num = ENA_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    ledc_channel_config(&motor_channel);

    // Configure ADC (oneshot)
    adc_oneshot_unit_handle_t adc_handle;
    adc_oneshot_unit_init_cfg_t init_cfg = {
        .unit_id = ADC_UNIT_1
    };
    adc_oneshot_new_unit(&init_cfg, &adc_handle);

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_12,   // 12-bit ADC
        .atten = ADC_ATTEN_DB_11       // full scale ~0-3.6V
    };
    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_6, &chan_cfg); // GPIO34

    while (1) {
        int pot_value = 0;
        adc_oneshot_read(adc_handle, ADC_CHANNEL_6, &pot_value);

        // Set motor speed (PWM duty)
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, pot_value);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

        // Motor direction example: forward
        gpio_set_level(IN1_GPIO, 0);
        gpio_set_level(IN2_GPIO, 1);

        ESP_LOGI(TAG, "Potentiometer: %d", pot_value);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
