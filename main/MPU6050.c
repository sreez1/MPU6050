#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

#define MPU_ADDR 0x68

void app_main(void)
{
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = GPIO_NUM_22,
        .sda_io_num = GPIO_NUM_21,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    i2c_master_bus_handle_t bus_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &bus_handle));

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MPU_ADDR,
        .scl_speed_hz = 100000,
    };

    i2c_master_dev_handle_t dev_handle;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_cfg, &dev_handle));

    //who_am_i
    uint8_t reg = 0x75, id = 0;
    ESP_ERROR_CHECK(i2c_master_transmit_receive(dev_handle, &reg, 1, &id, 1, 100));
    printf("WHO_AM_I = 0x%02x\n", id);


    //initializing register 0x68 with 0x00
    uint8_t wake[2] = {0x6B, 0x00};
    ESP_ERROR_CHECK(i2c_master_transmit(dev_handle, wake, 2, 100 ));

    //fOrever looop reading
    while(1){
        uint8_t start = 0x3B, buf[14];
        esp_err_t err = i2c_master_transmit_receive(dev_handle, &start, 1, buf, 14, 100);
        if(err != ESP_OK){
            printf("read failed: %s\n", esp_err_to_name(err));
            continue;
        }
        int16_t ax = (int16_t)((buf[0] << 8) | buf[1]);
        int16_t ay = (int16_t)((buf[2] << 8) | buf[3]);
        int16_t az = (int16_t)((buf[4] << 8) | buf[5]);
        int16_t t = (int16_t)((buf[6] << 8) | buf[7]);
        int16_t gx = (int16_t)((buf[8] << 8) | buf[9]);
        int16_t gy = (int16_t)((buf[10] << 8) | buf[11]);
        int16_t gz = (int16_t)((buf[12] << 8) | buf[13]);

        printf("acc %.2f %.2f %.2f g | gyro %.1f %.1f %.1f dps | %.1f C\n", ax / 16384.0, ay / 16384.0, az / 16384.0,
            gx / 131.0, gy / 131.0, gz / 131.0,
            t / 340.0 + 36.53);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
