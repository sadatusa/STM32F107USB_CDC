#include "aht15.h"
#include "stm32f1xx_hal.h"
#include "delay.h"

/* Pin definitions for Software I2C: SCL = PB6, SDA = PB7 */
#define SCL_HIGH()   (GPIOB->BSRR = (1U << 6))
#define SCL_LOW()    (GPIOB->BSRR = (1U << (6 + 16)))
#define SDA_HIGH()   (GPIOB->BSRR = (1U << 7))
#define SDA_LOW()    (GPIOB->BSRR = (1U << (7 + 16)))
#define READ_SCL()   ((GPIOB->IDR & (1U << 6)) ? 1 : 0)
#define READ_SDA()   ((GPIOB->IDR & (1U << 7)) ? 1 : 0)

static void i2c_delay(void)
{
    delay_us(5);
}

static void i2c_gpio_init(void)
{
    // Enable GPIOB peripheral clock
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;

    // Configure PB6 (SCL) and PB7 (SDA) as Output Open-Drain (Mode=11 50MHz, CNF=01 Open-Drain -> 0x7)
    GPIOB->CRL &= ~((0xFU << 24) | (0xFU << 28)); // Clear PB6, PB7 config
    GPIOB->CRL |=  ((0x7U << 24) | (0x7U << 28)); // Set PB6, PB7 to Open-Drain Output 50MHz

    SCL_HIGH();
    SDA_HIGH();
    i2c_delay();
}

static void i2c_start(void)
{
    SDA_HIGH();
    SCL_HIGH();
    i2c_delay();
    SDA_LOW();
    i2c_delay();
    SCL_LOW();
    i2c_delay();
}

static void i2c_stop(void)
{
    SDA_LOW();
    SCL_LOW();
    i2c_delay();
    SCL_HIGH();
    i2c_delay();
    SDA_HIGH();
    i2c_delay();
}

static uint8_t i2c_write_byte(uint8_t byte)
{
    for (int i = 7; i >= 0; i--) {
        if (byte & (1U << i)) {
            SDA_HIGH();
        } else {
            SDA_LOW();
        }
        i2c_delay();
        SCL_HIGH();
        i2c_delay();
        SCL_LOW();
    }
    
    // Release SDA for ACK
    SDA_HIGH();
    i2c_delay();
    SCL_HIGH();
    i2c_delay();
    uint8_t ack = READ_SDA();
    SCL_LOW();
    i2c_delay();

    return ack; // 0 = ACK, 1 = NACK
}

static uint8_t i2c_read_byte(uint8_t ack)
{
    uint8_t byte = 0;
    SDA_HIGH(); // Release bus for incoming data

    for (int i = 7; i >= 0; i--) {
        i2c_delay();
        SCL_HIGH();
        i2c_delay();
        if (READ_SDA()) {
            byte |= (1U << i);
        }
        SCL_LOW();
    }

    // Send ACK or NACK
    if (ack) {
        SDA_LOW();  // ACK (0)
    } else {
        SDA_HIGH(); // NACK (1)
    }
    i2c_delay();
    SCL_HIGH();
    i2c_delay();
    SCL_LOW();
    i2c_delay();
    SDA_HIGH();

    return byte;
}

int aht15_init(void)
{
    i2c_gpio_init();
    delay_ms(100);

    // Read status byte from AHT15
    i2c_start();
    if (i2c_write_byte((AHT15_I2C_ADDR << 1) | 1) != 0) {
        i2c_stop();
        return -1; // Sensor not responding
    }
    uint8_t status = i2c_read_byte(0); // NACK last byte
    i2c_stop();

    // Check if calibrated (bit 3 == 1)
    if (!(status & 0x08)) {
        // Send Initialization command [0xE1, 0x08, 0x00]
        i2c_start();
        i2c_write_byte((AHT15_I2C_ADDR << 1) | 0);
        i2c_write_byte(0xE1);
        i2c_write_byte(0x08);
        i2c_write_byte(0x00);
        i2c_stop();
        delay_ms(10);
    }

    return 0;
}

int aht15_read(float *humidity, float *temperature)
{
    if (!humidity || !temperature) return -1;

    // Trigger Measurement [0xAC, 0x33, 0x00]
    i2c_start();
    if (i2c_write_byte((AHT15_I2C_ADDR << 1) | 0) != 0) {
        i2c_stop();
        return -1; // Code -1: SCL Disconnected / Write Address NACK
    }
    i2c_write_byte(0xAC);
    i2c_write_byte(0x33);
    i2c_write_byte(0x00);
    i2c_stop();

    // Wait at least 80ms for measurement completion
    delay_ms(80);

    // Read 6 data bytes
    i2c_start();
    if (i2c_write_byte((AHT15_I2C_ADDR << 1) | 1) != 0) {
        i2c_stop();
        return -2; // Code -2: Read Address NACK
    }

    uint8_t data[6];
    for (int i = 0; i < 5; i++) {
        data[i] = i2c_read_byte(1); // ACK
    }
    data[5] = i2c_read_byte(0);     // NACK
    i2c_stop();

    // Check Busy flag (bit 7)
    if (data[0] & 0x80) {
        return -3; // Code -3: Measurement busy / invalid
    }

    // Extract 20-bit raw humidity: data[1] (8b), data[2] (8b), data[3] high nibble (4b)
    uint32_t raw_humidity = ((uint32_t)data[1] << 12) |
                            ((uint32_t)data[2] << 4)  |
                            ((uint32_t)(data[3] & 0xF0) >> 4);

    // Extract 20-bit raw temperature: data[3] low nibble (4b), data[4] (8b), data[5] (8b)
    uint32_t raw_temp = (((uint32_t)(data[3] & 0x0F)) << 16) |
                        ((uint32_t)data[4] << 8)            |
                         (uint32_t)data[5];

    *humidity = ((float)raw_humidity * 100.0f) / 1048576.0f;
    *temperature = (((float)raw_temp * 200.0f) / 1048576.0f) - 50.0f;

    return 0;
}
