#include <stdio.h>
#include "MAX30102_definitions.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "MAX30102_comunication.h"

// pin definitions
static const i2c_port_num_t i2c_port = 0; // I2C port number
static const gpio_num_t i2c_sda_pin = GPIO_NUM_21; // I2C SDA pin
static const gpio_num_t i2c_scl_pin = GPIO_NUM_22; // I2C SCL pin
static const uint8_t i2c_glitch_ignore_cnt = 7; // Glitch filter
static const uint32_t i2c_master_freq_hz = 100000; // I2C master frequency
static const uint8_t i2c_max30102_addr = 0x57; // MAX30102 I2C address




void app_main() {
    esp_err_t esp_ret;
    i2c_master_bus_handle_t i2c_bus;
    struct max30102_dev device;


    i2c_master_bus_config_t bus_config = {
        .i2c_port = i2c_port,
        .sda_io_num = i2c_sda_pin,
        .scl_io_num = i2c_scl_pin,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = i2c_glitch_ignore_cnt,
        .flags.enable_internal_pullup = 1,
    };

    // Initialize I2C bus
    esp_ret = i2c_new_master_bus(&bus_config, &i2c_bus);
    if (esp_ret != ESP_OK) {
        printf("Failed to create I2C master bus: %d\n", esp_ret);
        abort();
    }

    device.i2c_dev_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    device.i2c_dev_config.device_address = i2c_max30102_addr;
    device.i2c_dev_config.scl_speed_hz = i2c_master_freq_hz;

    //initialize max30102_dev on the bus
    esp_ret = i2c_master_bus_add_device(i2c_bus, &device.i2c_dev_config, &device.i2c_dev_handle);
    if (esp_ret != ESP_OK) {
        printf("Failed to add MAX30102 device to I2C bus: %d\n", esp_ret);
        abort();
    }
    
    // Initialize MAX30102 in multi-LED mode with reduced LED power
    esp_ret = init_multiled_mode(&device, 0x1F, 0x1F, MAX30102_SPO2_RANGE_4096 | MAX30102_SPO2_400_SPS | MAX30102_SPO2_LED_PW_411);
    if (esp_ret != ESP_OK) {
        printf("Failed to initialize multi-LED mode: %d\n", esp_ret);
        abort();
    }

    // set FIFO configuration: sample averaging = 4 (every sample is avg of 4 misurations), rollover enabled, almost full = 15
    esp_ret = max30102_set_register(&device, MAX30102_FIFO_CFG_ADDR, MAX30102_SMP_AVE_4 | MAX30102_FIFO_ROLL_OVER | 0x0F);
    if (esp_ret != ESP_OK) {
        printf("Failed to configure FIFO: %d\n", esp_ret);
        abort();
    }

    // Reset FIFO pointers
    esp_ret = reset_fifo_registers(&device);
    if (esp_ret != ESP_OK) {
        printf("Failed to reset FIFO registers: %d\n", esp_ret);
        abort();
    }

    while (1)
    {
        max30102_i2c_read_multiled_data(&device);
        vTaskDelay(100 / portTICK_PERIOD_MS); // 200ms delay - leggi ~20 campioni per volta
        
        // Stampa solo i primi 10 valori non-zero per non intasare il terminale
        printf("=== Buffer Status ===\n");
        for(int i = 0; i < MAX30102_BPM_SAMPLES_SIZE; i++) {
            if(RED_buffer[i] != 0 || IR_buffer[i] != 0) {
                printf("RED[%d]: %d, IR[%d]: %d, RED_filtered[%d]: %d, IR_filtered[%d]: %d\n", i, RED_buffer[i], i, IR_buffer[i], i, RED_dc_buffer[i], i, IR_dc_buffer[i]);
            }
        }
        printf("Recent index - RED: %d, IR: %d\n", RED_buffer_index, IR_buffer_index);
        vTaskDelay(1000 / portTICK_PERIOD_MS); // 1s delay before next printout
    }

   


}