#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "stdio-task/stdio-task.h"
#include "protocol-task.h"
#include "led-task/led-task.h"
#include "hardware/i2c.h"
#include "bme280-driver.h"


#define DEVICE_NAME  "RP2040 Control Device"
#define DEVICE_VRSN  "v1.0.0"

void rp2040_i2c_read(uint8_t* buffer, uint16_t length)
{
    i2c_read_timeout_us(i2c1, 0x76, buffer, length, false, 100000);
}

void rp2040_i2c_write(uint8_t* data, uint16_t size)
{
    i2c_write_timeout_us(i2c1, 0x76, data, size, false, 100000);
}

// Обработчик команды чтения регистров: read_reg <addr_hex> <count_dec>
void read_regs_callback(const char* args)
{
    uint32_t addr = 0;
    uint32_t N = 0;

    // Считываем адрес (в hex формате) и количество регистров (в обычном int)
    if (sscanf(args, "%x %u", &addr, &N) != 2) {
        printf("Usage: read_reg <addr_hex> <count_dec>\n");
        return;
    }

    // Строгие проверки безопасности согласно ТЗ
    if (addr > 0xFF || N > 0xFF || (addr + N) > 0x100) {
        printf("Error: Invalid address or range (must be <= 0xFF, limits inside [0x00..0xFF])\n");
        return;
    }

    // Гарантированный буфер на 256 байт
    uint8_t buffer[256] = {0};

    // Вызываем функцию нашего независимого драйвера
    bme280_read_regs((uint8_t)addr, buffer, (uint8_t)N);

    // Красивый вывод результатов в терминал
    for (int i = 0; i < (int)N; i++) {
        printf("bme280 register [0x%X] = 0x%X\n", addr + i, buffer[i]);
    }
}

void version_callback(const char* args)
{
    printf("device name: '%s', firmware version: %s\n", DEVICE_NAME, DEVICE_VRSN);
}

void led_on_callback(const char* args)
{
    led_task_state_set(LED_STATE_ON);
    printf("LED turned ON\n");
}

void led_off_callback(const char* args)
{
    led_task_state_set(LED_STATE_OFF);
    printf("LED turned OFF\n");
}

void led_blink_callback(const char* args)
{
    led_task_state_set(LED_STATE_BLINK);
    printf("LED blinking started\n");
}

void led_blink_set_period_ms_callback(const char* args)
{
    uint period_ms = 0;
    sscanf(args, "%u", &period_ms);

    if (period_ms == 0)
    {
        printf("Error: invalid period value. Usage: set_period <milliseconds>\n");
        return;
    }

    led_task_set_blink_period_ms(period_ms);
    printf("LED blink period set to %u ms\n", period_ms);
}

void help_callback(const char* args) {
    int i = 0;

    while (device_api[i].command_name != NULL) {
        printf("Команда '%s': '%s'\n",
                device_api[i].command_name,
                device_api[i].command_help);
        i++;
    }
}

void mem_callback(const char* args)
{
    uint32_t addr = 0;
    if (sscanf(args, "%x", &addr) != 1) {
        printf("Usage: mem <hex_address>\n");
        return;
    }

    uint32_t value = *(volatile uint32_t*)addr;

    printf("Memory at 0x%08X: 0x%08X\n", addr, value);
}


void wmem_callback(const char* args)
{
    uint32_t addr = 0;
    uint32_t value = 0;


    if (sscanf(args, "%x %x", &addr, &value) != 2) {
        printf("Usage: wmem <hex_address> <hex_value>\n");
        return;
    }

    *(volatile uint32_t*)addr = value;

    printf("Wrote 0x%08X to 0x%08X\n", value, addr);
}

void write_reg_callback(const char* args)
{
    uint32_t addr = 0;
    uint32_t val = 0;

    // Считываем оба аргумента как шестнадцатеричные числа
    if (sscanf(args, "%x %x", &addr, &val) != 2) {
        printf("Usage: write_reg <addr_hex> <value_hex>\n");
        return;
    }

    // Проверки безопасности: адрес и значение должны укладываться в 8 бит (1 байт)
    if (addr > 0xFF || val > 0xFF) {
        printf("Error: Address and Value must be hex numbers between 0x00 and 0xFF\n");
        return;
    }

    // Вызываем функцию нашего драйвера
    bme280_write_reg((uint8_t)addr, (uint8_t)val);

    printf("Successfully wrote 0x%02X to BME280 register [0x%02X]\n", val, addr);
}

api_t device_api[] =
{
    {"version", version_callback, "get device name and firmware version"},
    {"on", led_on_callback, "turn LED on"},
    {"off", led_off_callback, "turn LED off"},
    {"blink", led_blink_callback, "make LED blink"},
    {"set_period", led_blink_set_period_ms_callback, "set blink period in milliseconds"},
    {"help", help_callback, "print commands description"},
    {"mem", mem_callback, "read memory: mem <hex_addr>"},
    {"wmem", wmem_callback, "write memory: wmem <hex_addr> <hex_val>"},
    {"version", version_callback, "print device version"},
    {"read_reg", read_regs_callback, "read N registers from BME280: read_reg <addr> <N>"},
    {"write_reg", write_reg_callback, "write to BME280 register: write_reg <addr> <val>"},

    {NULL, NULL, NULL}, 
};



int main()
{
    stdio_task_init();
    protocol_task_init(device_api);
    led_task_init();

    // 1. Инициализируем аппаратный модуль i2c1 на частоту 100 кГц
    i2c_init(i2c1, 100000);

    // 2. Переводим ножки GP14 и GP15 в режим работы I2C шины
    gpio_set_function(14, GPIO_FUNC_I2C);
    gpio_set_function(15, GPIO_FUNC_I2C);

    // Включаем подтягивающие резисторы (Pull-up) на линиях SDA и SCL, 
    // если их нет на самой платке датчика BME280
    gpio_pull_up(14);
    gpio_pull_up(15);

    // 3. Инициализируем независимый драйвер bme280, передав ему функции управления шиной
    bme280_init(rp2040_i2c_read, rp2040_i2c_write);

    while (1)
    {
        char* command_string = stdio_task_handle();
        protocol_task_handle(command_string);
        led_task_handle();
    }

    return 0;
}
