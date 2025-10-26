#include "MAX30102_comunication.h"
esp_err_t max30102_set_register(struct max30102_dev *device, uint8_t reg,uint8_t mode){
    uint8_t txbuf[2];
    txbuf[0] = reg;
    txbuf[1] = mode;
    esp_err_t esp_ret = i2c_master_transmit(device->i2c_dev_handle, txbuf, sizeof(txbuf), 1000);
    return esp_ret;
}

esp_err_t init_multiled_mode(struct max30102_dev *device, uint8_t led_red_power, uint8_t led_ir_power) {
    esp_err_t esp_ret;
    esp_ret = max30102_set_register(&device, MAX30102_MODE_CFG_ADDR, MAX30102_RESET);
    if (esp_ret != ESP_OK) {
        return esp_ret;
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    esp_ret = max30102_set_register(&device, MAX30102_SPO2_CFG_ADDR, MAX30102_SPO2_RANGE_4096 | MAX30102_SPO2_400_SPS | MAX30102_SPO2_LED_PW_411);
    if (esp_ret != ESP_OK) {
        return esp_ret;
    }
    esp_ret = max30102_set_register(&device, MAX30102_LED1_PA_ADDR, led_red_power); // Ridotto da 0xFF a 0x1F (~6.4mA)
    if (esp_ret != ESP_OK) {
        return esp_ret;
    }
    esp_ret = max30102_set_register(&device, MAX30102_LED2_PA_ADDR, led_ir_power); // Ridotto da 0xFF a 0x1F (~6.4mA)
    if (esp_ret != ESP_OK) {
        return esp_ret;
    }
    esp_ret = max30102_set_register(&device, MAX30102_SLOT_1_2_ADDR, 0x21);
    if (esp_ret != ESP_OK) {
        return esp_ret;
    }
    esp_ret = max30102_set_register(&device, MAX30102_MODE_CFG_ADDR, MAX30102_MULTILED_MODE);
    if (esp_ret != ESP_OK) {
        return esp_ret;
    }
    return ESP_OK;
}

esp_err_t reset_fifo_registers(struct max30102_dev *device) {
    esp_err_t esp_ret;
    esp_ret = max30102_set_register(&device, MAX30102_FIFO_WR_PTR_ADDR, 0x00);
    if (esp_ret != ESP_OK) {
        printf("Failed to reset FIFO write pointer: %d\n", esp_ret);
        abort();
    }
    
    esp_ret = max30102_set_register(&device, MAX30102_FIFO_RD_PTR_ADDR, 0x00);
    if (esp_ret != ESP_OK) {
        printf("Failed to reset FIFO read pointer: %d\n", esp_ret);
        abort();
    }
    
    esp_ret = max30102_set_register(&device, MAX30102_FIFO_OVF_CTR_ADDR, 0x00);
    if (esp_ret != ESP_OK) {
        printf("Failed to reset FIFO overflow counter: %d\n", esp_ret);
        abort();
    }
    printf("FIFO pointers reset\n");
    return ESP_OK;
}