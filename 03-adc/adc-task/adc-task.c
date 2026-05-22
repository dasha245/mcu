#include "adc-task.h"
#include "hardware/adc.h"
#include "stdio.h"
#include "string.h"
#include "pico/stdlib.h"

const uint ADC_GPIO_PIN = 26;
const uint ADC_CHANNEL_VOLTAGE = 0;
const uint ADC_CHANNEL_TEMP = 4;
const float ADC_CONVERSION_FACTOR = 3.3f / 4096.0f;

adc_task_state_t adc_state = ADC_TASK_STATE_IDLE;
uint64_t adc_ts = 0;
uint32_t ADC_TASK_MEAS_PERIOD_US = 100000;
void adc_task_init(void)
{
    adc_init();
    adc_gpio_init(ADC_GPIO_PIN);
    adc_set_temp_sensor_enabled(true);
    
    adc_state = ADC_TASK_STATE_IDLE;
    adc_ts = 0;
}

float adc_task_read_voltage(void)
{
    adc_select_input(ADC_CHANNEL_VOLTAGE);
    uint16_t voltage_counts = adc_read();
    return (float)voltage_counts * ADC_CONVERSION_FACTOR;
}

float adc_task_read_temperature(void)
{
    adc_select_input(ADC_CHANNEL_TEMP);
    uint16_t temp_counts = adc_read();
    float temp_V = (float)temp_counts * ADC_CONVERSION_FACTOR;
    return 27.0f - (temp_V - 0.706f) / 0.001721f;
}

void adc_task_set_state(adc_task_state_t state)
{
    adc_state = state;
}

void adc_task_handle(void)
{
    switch (adc_state)
    {
        case ADC_TASK_STATE_IDLE:
            break;

        case ADC_TASK_STATE_RUN:
            if (time_us_64() > adc_ts)
            {
                adc_ts = time_us_64() + ADC_TASK_MEAS_PERIOD_US;

                float voltage_V = adc_task_read_voltage();
                float temp_C = adc_task_read_temperature();

                printf("%f %f\n", voltage_V, temp_C);
            }
            break;

        default:
            break;
    }
}