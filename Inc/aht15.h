#ifndef AHT15_H
#define AHT15_H

#include <stdint.h>

#define AHT15_I2C_ADDR         0x38

typedef struct {
    float humidity;     // %RH (0.0 to 100.0)
    float temperature;  // Temperature in °C (-40.0 to 85.0)
} AHT15_Data_t;

/**
 * @brief Initialize the AHT15 sensor and underlying I2C interface.
 * @return 0 on success, non-zero on failure.
 */
int aht15_init(void);

/**
 * @brief Read temperature and relative humidity from AHT15.
 * @param humidity Pointer to store humidity percentage.
 * @param temperature Pointer to store temperature in degrees Celsius.
 * @return 0 on success, non-zero on failure.
 */
int aht15_read(float *humidity, float *temperature);

#endif /* AHT15_H */
