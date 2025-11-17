#include <stdio.h>
#include "MAX30102_definitions.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "MAX30102.h"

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
    
    // Initialize MAX30102 in multi-LED mode with balanced LED power
    esp_ret = init_hr_mode(&device,0x1F, 0x1F, MAX30102_SPO2_RANGE_4096 | MAX30102_SPO2_50_SPS | MAX30102_SPO2_LED_PW_411);
    if (esp_ret != ESP_OK) {
        printf("Failed to initialize multi-LED mode: %d\n", esp_ret);
        abort();
    }

    // set FIFO configuration: sample averaging = 4 (every sample is avg of 4 misurations), rollover enabled, almost full = 10
    esp_ret = max30102_set_register(&device, MAX30102_FIFO_CFG_ADDR, MAX30102_SMP_AVE_4 | MAX30102_FIFO_ROLL_OVER | 0x0A);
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
     
    // Test della comunicazione I2C - leggiamo il Chip ID
    uint8_t chip_id_reg = MAX30102_CHIP_ID_ADDR;
    uint8_t chip_id_data = 0;
    esp_ret = i2c_master_transmit_receive(device.i2c_dev_handle, &chip_id_reg, 1, &chip_id_data, 1, 1000);
    if (esp_ret != ESP_OK) {
        printf("Failed to read chip ID: %d\n", esp_ret);
        abort();
    }
    printf("Chip ID: 0x%02X (expected: 0x15)\n", chip_id_data);

    // Test della comunicazione I2C - leggiamo il Chip ID

    esp_ret = i2c_master_transmit_receive(device.i2c_dev_handle, &chip_id_reg, 1, &chip_id_data, 1, 1000);
    if (esp_ret != ESP_OK) {
        printf("Failed to read chip ID: %d\n", esp_ret);
        abort();
    }
    printf("Chip ID: 0x%02X (expected: 0x15)\n", chip_id_data);

    // Abilitiamo l'interrupt A_FULL (FIFO almost full)
    esp_ret = max30102_set_register(&device, MAX30102_INT_ENABLE1_ADDR, 0x80);
    if (esp_ret != ESP_OK) {
        printf("Failed to enable interrupts: %d\n", esp_ret);
        abort();
    }
    printf("Interrupts enabled\n");

    uint8_t interrupt_count = 0;
    while (1)
    {   
        // // Leggiamo sia INT_STATUS1 che INT_STATUS2
        // uint8_t int_status1_reg = MAX30102_INT_STATUS1_ADDR;
        // uint8_t int_status1_data = 0;
        // esp_ret = i2c_master_transmit_receive(device.i2c_dev_handle, &int_status1_reg, 1, &int_status1_data, 1, 1000);
        // if (esp_ret != ESP_OK) {
        //     printf("Failed to read INT_STATUS1: %d\n", esp_ret);
        //     abort();
        // }

        // uint8_t int_status2_reg = MAX30102_INT_STATUS2_ADDR;
        // uint8_t int_status2_data = 0;
        // esp_ret = i2c_master_transmit_receive(device.i2c_dev_handle, &int_status2_reg, 1, &int_status2_data, 1, 1000);
        // if (esp_ret != ESP_OK) {
        //     printf("Failed to read INT_STATUS2: %d\n", esp_ret);
        //     abort();
        // }

        // // Leggiamo i FIFO pointers
        // uint8_t fifo_wr_reg = MAX30102_FIFO_WR_PTR_ADDR;
        // uint8_t fifo_wr_data = 0;
        // esp_ret = i2c_master_transmit_receive(device.i2c_dev_handle, &fifo_wr_reg, 1, &fifo_wr_data, 1, 1000);
        
        // uint8_t fifo_rd_reg = MAX30102_FIFO_RD_PTR_ADDR;
        // uint8_t fifo_rd_data = 0;
        // esp_ret = i2c_master_transmit_receive(device.i2c_dev_handle, &fifo_rd_reg, 1, &fifo_rd_data, 1, 1000);

        // // Calcoliamo quanti campioni ci sono nel FIFO
        // int samples_available = (fifo_wr_data - fifo_rd_data) & 0x1F;  // modulo 32

        // // Stampiamo solo se c'è attività o interrupt
        // if (int_status1_data != 0 || int_status2_data != 0 || samples_available > 5) {
        //     printf("INT1: 0x%02X, INT2: 0x%02X, WR_PTR: %d, RD_PTR: %d, Samples: %d\n", 
        //            int_status1_data, int_status2_data, fifo_wr_data, fifo_rd_data, samples_available);
            
        //     if (int_status1_data & 0x80) {
        //         printf("A_FULL interrupt detected!\n");
        //         interrupt_count++;
        //     }
        // }
        // vTaskDelay(100 / portTICK_PERIOD_MS); 
        max30102_i2c_read_multiled_data_one(&device);
        vTaskDelay(50 / portTICK_PERIOD_MS); 
    }
   


}