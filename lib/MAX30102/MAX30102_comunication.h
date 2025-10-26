#ifndef MAX30102_COMUNICATION_H_
#define MAX30102_COMUNICATION_H_

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"
#include "MAX30102_definitions.h"



/*!
 * @brief Set a register value on the MAX30102 sensor
 *
 * @param[in] device : Pointer to the MAX30102 device structure
 * @param[in] reg    : Register address to write to
 * @param[in] mode   : Value to write to the register
 *
 * @return ESP error code
 * @retval ESP_OK : Success
 * @retval Other  : I2C communication error
 */
esp_err_t max30102_set_register(struct max30102_dev *device, uint8_t reg, uint8_t mode);
esp_err_t init_multiled_mode(struct max30102_dev *device, uint8_t led_red_power, uint8_t led_ir_power);
esp_err_t reset_fifo_registers(struct max30102_dev *device);
#endif /* MAX30102_COMUNICATION_H_ */