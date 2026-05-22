#include "bme280-driver.h"

// Статическая переменная контекста (скрыта внутри этого файла)
static bme280_ctx_t bme280_ctx = {0};

void bme280_init(bme280_i2c_read i2c_read, bme280_i2c_write i2c_write)
{
    // Сохраняем переданные функции работы с «железом» в наш контекст
    bme280_ctx.i2c_read = i2c_read;
    bme280_ctx.i2c_write = i2c_write;
}

void bme280_read_regs(uint8_t start_reg_address, uint8_t* buffer, uint8_t length)
{
    // Проверяем, что указатели на функции I2C инициализированы
    if (!bme280_ctx.i2c_write || !bme280_ctx.i2c_read) {
        return;
    }

    // Массив из 1 элемента, содержащий адрес стартового регистра
    uint8_t data[1] = {start_reg_address};

    // 1. Отправляем на шину I2C адрес регистра, с которого хотим начать чтение
    bme280_ctx.i2c_write(data, sizeof(data));

    // 2. Читаем по шине I2C желаемое количество байт прямо в буфер пользователя
    bme280_ctx.i2c_read(buffer, length);
}

void bme280_write_reg(uint8_t reg_address, uint8_t value)
{
    // Проверяем, что указатель на функцию записи I2C инициализирован
    if (!bme280_ctx.i2c_write) {
        return;
    }

    // Создаем массив: первый байт — адрес регистра, второй — значение
    uint8_t data[2] = {reg_address, value};

    // Отправляем пакет из 2-х байт в I2C шину
    bme280_ctx.i2c_write(data, sizeof(data));
}