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
    esp_ret = init_multiled_mode(&device, 0x1F, 0x1F);
    if (esp_ret != ESP_OK) {
        printf("Failed to initialize multi-LED mode: %d\n", esp_ret);
        abort();
    }

    // Step 7: Configura il FIFO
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
        // Leggi i puntatori FIFO ad ogni iterazione
        uint8_t wr_ptr_addr = MAX30102_FIFO_WR_PTR_ADDR;
        uint8_t rd_ptr_addr = MAX30102_FIFO_RD_PTR_ADDR;
        uint8_t wr_ptr, rd_ptr;

        i2c_master_transmit_receive(device.i2c_dev_handle, &wr_ptr_addr, 1, &wr_ptr, 1, 1000);
        i2c_master_transmit_receive(device.i2c_dev_handle, &rd_ptr_addr, 1, &rd_ptr, 1, 1000);

        uint8_t num_samples = (wr_ptr - rd_ptr) & 0x1F;  // FIFO è profonda 32 campioni (5 bit)
        
        printf("Running... WR_PTR: %d, RD_PTR: %d, Samples: %d\n", wr_ptr, rd_ptr, num_samples);
        
        // Se ci sono campioni disponibili, leggi solo i primi 5 (per non svuotare tutto il FIFO)
        if (num_samples > 0) {
            int samples_to_read = (num_samples > 5) ? 5 : num_samples;
            printf("Reading %d samples from FIFO...\n", samples_to_read);
            
            for (int i = 0; i < samples_to_read; i++) {
                // In modalità MULTILED con 2 LED, ogni campione è di 6 bytes (3 per LED)
                uint8_t fifo_data_addr = MAX30102_FIFO_DATA_ADDR;
                uint8_t sample_data[6]; // 3 bytes per LED1 + 3 bytes per LED2
                
                // Leggi 6 bytes dal registro FIFO_DATA
                esp_err_t read_result = i2c_master_transmit_receive(device.i2c_dev_handle, 
                                                                  &fifo_data_addr, 1, 
                                                                  sample_data, 6, 1000);
                
                if (read_result == ESP_OK) {
                    // Ricostruisci i valori a 18 bit per ciascun LED
                    uint32_t led1_value = ((uint32_t)sample_data[0] << 16) | 
                                         ((uint32_t)sample_data[1] << 8) | 
                                         sample_data[2];
                    led1_value &= 0x3FFFF; // Maschera per 18 bit
                    
                    uint32_t led2_value = ((uint32_t)sample_data[3] << 16) | 
                                         ((uint32_t)sample_data[4] << 8) | 
                                         sample_data[5];
                    led2_value &= 0x3FFFF; // Maschera per 18 bit
                    
                    printf("Sample %d - LED1 (Red): %lu, LED2 (IR): %lu\n", 
                           i+1, led1_value, led2_value);
                } else {
                    printf("Failed to read FIFO data: %d\n", read_result);
                    break;
                }
            }
        }
        
        vTaskDelay(500 / portTICK_PERIOD_MS); // 500ms delay between reads
    }

   


}