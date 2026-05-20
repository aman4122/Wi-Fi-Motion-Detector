/* Scan Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

/*
    This example shows how to use the All Channel Scan or Fast Scan to connect
    to a Wi-Fi network.

    In the Fast Scan mode, the scan will stop as soon as the first network matching
    the SSID is found. In this mode, an application can set threshold for the
    authentication mode and the Signal strength. Networks that do not meet the
    threshold requirements will be ignored.

    In the All Channel Scan mode, the scan will end only after all the channels
    are scanned, and connection will start with the best network. The networks
    can be sorted based on Authentication Mode or Signal Strength. The priority
    for the Authentication mode is:  WPA2 > WPA > WEP > Open
*/
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
// #include "driver/i2c.h"

/* Set the SSID and Password via project configuration, or can set directly here */
#define DEFAULT_SSID CONFIG_EXAMPLE_WIFI_SSID
#define DEFAULT_PWD CONFIG_EXAMPLE_WIFI_PASSWORD

#if CONFIG_EXAMPLE_WIFI_ALL_CHANNEL_SCAN
#define DEFAULT_SCAN_METHOD WIFI_ALL_CHANNEL_SCAN
#elif CONFIG_EXAMPLE_WIFI_FAST_SCAN
#define DEFAULT_SCAN_METHOD WIFI_FAST_SCAN
#else
#define DEFAULT_SCAN_METHOD WIFI_FAST_SCAN
#endif /*CONFIG_EXAMPLE_SCAN_METHOD*/

#if CONFIG_EXAMPLE_WIFI_CONNECT_AP_BY_SIGNAL
#define DEFAULT_SORT_METHOD WIFI_CONNECT_AP_BY_SIGNAL
#elif CONFIG_EXAMPLE_WIFI_CONNECT_AP_BY_SECURITY
#define DEFAULT_SORT_METHOD WIFI_CONNECT_AP_BY_SECURITY
#else
#define DEFAULT_SORT_METHOD WIFI_CONNECT_AP_BY_SIGNAL
#endif /*CONFIG_EXAMPLE_SORT_METHOD*/

#if CONFIG_EXAMPLE_FAST_SCAN_THRESHOLD
#define DEFAULT_RSSI CONFIG_EXAMPLE_FAST_SCAN_MINIMUM_SIGNAL
#if CONFIG_EXAMPLE_FAST_SCAN_WEAKEST_AUTHMODE_OPEN
#define DEFAULT_AUTHMODE WIFI_AUTH_OPEN
#elif CONFIG_EXAMPLE_FAST_SCAN_WEAKEST_AUTHMODE_WEP
#define DEFAULT_AUTHMODE WIFI_AUTH_WEP
#elif CONFIG_EXAMPLE_FAST_SCAN_WEAKEST_AUTHMODE_WPA
#define DEFAULT_AUTHMODE WIFI_AUTH_WPA_PSK
#elif CONFIG_EXAMPLE_FAST_SCAN_WEAKEST_AUTHMODE_WPA2
#define DEFAULT_AUTHMODE WIFI_AUTH_WPA2_PSK
#else
#define DEFAULT_AUTHMODE WIFI_AUTH_OPEN
#endif
#else
#define DEFAULT_RSSI -127
#define DEFAULT_AUTHMODE WIFI_AUTH_OPEN
#endif /*CONFIG_EXAMPLE_FAST_SCAN_THRESHOLD*/

static const char *TAG = "scan";

// #define I2C_MASTER_SCL_IO 22
// #define I2C_MASTER_SDA_IO 21
// #define I2C_MASTER_NUM I2C_NUM_0
// #define I2C_MASTER_FREQ_HZ 100000

// #define LCD_ADDR 0x27

// #define LCD_BACKLIGHT 0x08
// #define ENABLE 0x04

// void lcd_send_nibble(uint8_t nibble, uint8_t rs)
// {
//     uint8_t data;

//     data = nibble | LCD_BACKLIGHT | rs;

//     i2c_master_write_to_device(I2C_MASTER_NUM,
//                                LCD_ADDR,
//                                &data,
//                                1,
//                                pdMS_TO_TICKS(100));

//     data |= ENABLE;

//     i2c_master_write_to_device(I2C_MASTER_NUM,
//                                LCD_ADDR,
//                                &data,
//                                1,
//                                pdMS_TO_TICKS(100));

//     vTaskDelay(pdMS_TO_TICKS(1));

//     data &= ~ENABLE;

//     i2c_master_write_to_device(I2C_MASTER_NUM,
//                                LCD_ADDR,
//                                &data,
//                                1,
//                                pdMS_TO_TICKS(100));
// }

// void lcd_send_byte(uint8_t data, uint8_t rs)
// {
//     lcd_send_nibble(data & 0xF0, rs);
//     lcd_send_nibble((data << 4) & 0xF0, rs);
// }

// void lcd_command(uint8_t cmd)
// {
//     lcd_send_byte(cmd, 0);
// }

// void lcd_data(uint8_t data)
// {
//     lcd_send_byte(data, 1);
// }

// void lcd_init()
// {
//     vTaskDelay(pdMS_TO_TICKS(50));

//     lcd_command(0x33);
//     lcd_command(0x32);
//     lcd_command(0x28);
//     lcd_command(0x0C);
//     lcd_command(0x06);

//     vTaskDelay(pdMS_TO_TICKS(5));
// }

// void lcd_set_cursor(uint8_t row, uint8_t col)
// {
//     uint8_t pos;

//     if (row == 0)
//         pos = 0x80 + col;
//     else
//         pos = 0xC0 + col;

//     lcd_command(pos);
// }

// void lcd_print(char *str)
// {
//     while (*str)
//     {
//         lcd_data(*str++);
//     }
// }

// void i2c_master_init()
// {
//     i2c_config_t conf = {
//         .mode = I2C_MODE_MASTER,
//         .sda_io_num = I2C_MASTER_SDA_IO,
//         .scl_io_num = I2C_MASTER_SCL_IO,
//         .sda_pullup_en = GPIO_PULLUP_ENABLE,
//         .scl_pullup_en = GPIO_PULLUP_ENABLE,
//         .master.clk_speed = I2C_MASTER_FREQ_HZ,
//     };

//     i2c_param_config(I2C_MASTER_NUM, &conf);

//     i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
// }

void MotionDetector(void *param)
{

    int rssiValues[120];

    for (int i = 0; i < 120; i++)
    {

        wifi_ap_record_t ap;

        esp_err_t err = esp_wifi_sta_get_ap_info(&ap);

        if (err == ESP_OK)
        {

            int strength = ap.rssi;

            rssiValues[i] = strength;

            printf("%d\n", strength);

            if (strength < -35)
            {
                gpio_set_level(GPIO_NUM_19, 1);
                gpio_set_level(GPIO_NUM_2, 1);

                gpio_set_level(GPIO_NUM_18, 0);

                // lcd_command(0x01);

                // lcd_set_cursor(0, 0);

                // lcd_print("MOTION DETECT");
            }
            else
            {
                gpio_set_level(GPIO_NUM_19, 0);
                gpio_set_level(GPIO_NUM_2, 0);

                gpio_set_level(GPIO_NUM_18, 1);

                // lcd_command(0x01);

                // lcd_set_cursor(0, 0);

                // lcd_print("NO MOTION");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }

    printf("Data Collection Finished\n");

    vTaskDelete(NULL);
}

static void event_handler(void *arg, esp_event_base_t event_base,
                          int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));

        xTaskCreate(&MotionDetector, "MotionDetector", 4096, NULL, 5, NULL);
    }
}

/* Initialize Wi-Fi as sta and set scan method */
static void fast_scan(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL));

    // Initialize default station as network interface instance (esp-netif)
    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();
    assert(sta_netif);

    // Initialize and start WiFi
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "altair",
            .password = "kuchnahi",
            .scan_method = DEFAULT_SCAN_METHOD,
            .sort_method = DEFAULT_SORT_METHOD,
            .threshold.rssi = DEFAULT_RSSI,
            .threshold.authmode = DEFAULT_AUTHMODE,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

// void lcd_test()
// {
//     uint8_t data[1];

//     data[0] = 0x08;

//     i2c_master_write_to_device(I2C_MASTER_NUM,
//                                LCD_ADDR,
//                                data,
//                                1,
//                                pdMS_TO_TICKS(1000));
// }

void app_main(void)
{
    gpio_set_direction(GPIO_NUM_19, GPIO_MODE_OUTPUT);

    gpio_set_direction(GPIO_NUM_18, GPIO_MODE_OUTPUT);

    gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);

    // i2c_master_init();

    // lcd_init();

    // lcd_set_cursor(0, 0);

    // lcd_print("SYSTEM READY");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    fast_scan();
}
