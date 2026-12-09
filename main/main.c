#include <stdio.h>

#include <driver/i2c_master.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

//Settings for the I2C master
static const i2c_port_num_t i2c_port = 0; // one of the 2 I2C ports selected from the esp32
static const gpio_num_t i2c_sda_pin = 21; // GPIO21 for data pin
static const gpio_num_t i2c_scl_pin = 22; // GPIO22 for clock
static const uint8_t i2c_glitch_ignore_cnt = 7; // how many glitches it will ignore when sending data along the master bus
static const uint32_t mpu6050_scl_speed_hz = 100000; // 100kHz
static const uint32_t sleep_time_ms = 500; // time between each reading

// Constants/Registers
static const uint8_t mpu6050_reg_pwr_mgmt = 0x6B; // register for waking the mpu6050
static const uint8_t mpu6050_addr = 0x68; // address of the mpu6050
static const uint8_t mpu6050_reg_accel = 0x3B; // Holds the HIGH byte for the accelerometer readings
static const uint8_t mpu6050_gyro_addr = 0x43; // Hold the HIGH byte for the gyro readings

void app_main(void)
{
    esp_err_t esp_ret;
    i2c_master_bus_handle_t i2c_bus; /* pointer to the chunk of memory where the 
                                        configuration, status and internal states
                                        for the specific hardware peripheral are stored. We will pass this pointer into the calling function for the sensor */
    i2c_master_dev_handle_t mpu6050_dev; /* the information for the frequency, address etc.
                                        has already been stored into the constants. To avoid repeatedly writing it down we use dev handle to make it cleaner. */
    uint8_t accel_reg;
    uint8_t accel_data[6]; // data from sensor is 16 bits but esp32 i2c register only handles 8 bit calculations so each 16 bit data is split.
    int16_t accel_x = 0;
    int16_t accel_y = 0;
    int16_t accel_z = 0;

    uint8_t gyro_reg;
    uint8_t gyro_data[6];
    int16_t gyro_x = 0;
    int16_t gyro_y = 0;
    int16_t gyro_z = 0;

    // Set I2C bus configuration
    i2c_master_bus_config_t bus_config = {
        .i2c_port = i2c_port, // port number from before
        .sda_io_num = i2c_sda_pin, // GPIO config
        .scl_io_num = i2c_scl_pin, // GPIO config
        .clk_source = I2C_CLK_SRC_DEFAULT, // reference the clock
        .glitch_ignore_cnt = i2c_glitch_ignore_cnt, // glitches to ignore from before.
        .flags.enable_internal_pullup = true, // we can use the interanal pullup resistors in esp32 without needing external resistors.
    };
    
    // Initialise the I2C bus
    esp_ret = i2c_new_master_bus(&bus_config, &i2c_bus); // final allocation of the i2c bus
    if(esp_ret != ESP_OK){
        printf("Error: Failed to initialise I2C bus\n");
        abort();
    } // check for any errors and exits function in case of error

    // Set I2C device configuration 
    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_7, // address length
        .device_address  = mpu6050_addr, // device address
        .scl_speed_hz = mpu6050_scl_speed_hz, // clock speed
    };

    // Initialise the mpu6050 I2C device on the bus
    esp_ret = i2c_master_bus_add_device(i2c_bus, &dev_config, &mpu6050_dev);
    if(esp_ret != ESP_OK){
        printf("Error: Failed to initialise I2C bus\n");
        abort();
    } // check for any errors and exits function in case of error


    // Super Loop
    while (1) {
        // Delay
        vTaskDelay(sleep_time_ms / portTICK_PERIOD_MS);
        
        // Wake up the mpu6050 
        uint8_t wake_cmd[2] = {mpu6050_reg_pwr_mgmt, 0x00}; // send the data byte for waking up the mpu6050
        esp_ret = i2c_master_transmit(mpu6050_dev, wake_cmd, sizeof(wake_cmd), -1); // writing to wake up the mpu6050
        if (esp_ret != ESP_OK) {
            printf("Error: Failed to initialise I2C bus\n");
        }

        accel_reg = mpu6050_reg_accel;

        // Read/Write to mpu6050
        esp_ret = i2c_master_transmit(mpu6050_dev, &accel_reg, sizeof(accel_reg), -1);
        if (esp_ret != ESP_OK) {
            printf("Error: Failed to transmit to esp32\n");
        }

        esp_ret = i2c_master_receive(mpu6050_dev, accel_data, sizeof(accel_data), -1); // reading the data from the mpu6050
        if (esp_ret != ESP_OK) {
            printf("Error: Failed to receive from esp32\n");
        } else {
            accel_x = (int16_t)(accel_data[0] << 8 | accel_data[1]);
            accel_y = (int16_t)(accel_data[2] << 8 | accel_data[3]);
            accel_z = (int16_t)(accel_data[4] << 8 | accel_data[5]);

            printf("\r\033[1AAcceleration | X: %6d | Y: %6d | Z:  %6d\n", accel_x, accel_y, accel_z);
        }

        gyro_reg = mpu6050_gyro_addr;

        esp_ret = i2c_master_transmit(mpu6050_dev, &gyro_reg, sizeof(gyro_reg), -1);
        if (esp_ret != ESP_OK) {
            printf("Error: Failed to transmit to esp32\n");
        }

        esp_ret = i2c_master_receive(mpu6050_dev, gyro_data, sizeof(gyro_data), -1);
        if (esp_ret != ESP_OK) {
            printf("Error: Failed to receive from esp32\n");
        } else {
            gyro_x = (int16_t)(gyro_data[0] << 8 | gyro_data[1]);
            gyro_y = (int16_t)(gyro_data[2] << 8 | gyro_data[3]);
            gyro_z = (int16_t)(gyro_data[4] << 8 | gyro_data[5]);

            printf("\rGyro | X: %6d | Y: %6d | Z:  %6d", gyro_x, gyro_y, gyro_z);
            fflush(stdout);
        }
    }
}
