#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_log.h"

// NimBLE Stack Includes
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

// --- GLOBAL VARIABLES ---
static uint8_t ble_addr_type;
uint16_t temp_handle;
int16_t latest_temperature = 0; 

// --- 1. THE ACCESS CALLBACK ---
// This MUST be defined before the GATT table that uses it
static int gatt_svr_chr_access(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt *ctxt, void *arg) {
    int rc = os_mbuf_append(ctxt->om, &latest_temperature, sizeof(latest_temperature));
    return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

// --- 2. THE GATT TABLE (Filing Cabinet) ---
static const struct ble_gatt_svc_def gatt_svr_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0x181A), // Environmental Sensing Service
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(0x2A6E), // Temperature Characteristic
                .access_cb = gatt_svr_chr_access, 
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY, 
                .val_handle = &temp_handle, 
            }, {
                0, // No more characteristics in this service
            }
        },
    }, {
        0, // No more services in the server
    }
};

// --- 3. ADVERTISING & SYNC ---
void ble_app_advertise(void) {
    struct ble_gap_adv_params adv_params;
    struct ble_hs_adv_fields fields;
    const char *device_name;

    memset(&fields, 0, sizeof(fields));
    device_name = ble_svc_gap_device_name();
    fields.name = (uint8_t *)device_name;
    fields.name_len = strlen(device_name);
    fields.name_is_complete = 1;
    ble_gap_adv_set_fields(&fields);

    memset(&adv_params, 0, sizeof(adv_params));
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND; 
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN; 

    ble_gap_adv_start(ble_addr_type, NULL, BLE_HS_FOREVER, &adv_params, NULL, NULL);
    ESP_LOGI("BLE", "Advertising started!");
}

void ble_app_on_sync(void) {
    ble_hs_id_infer_auto(0, &ble_addr_type); 
    ble_app_advertise();                     
}

// --- 4. NIMBLE HOST TASK ---
void ble_host_task(void *param) {
    ESP_LOGI("BLE", "NimBLE Task Started");
    nimble_port_run(); 
    nimble_port_freertos_deinit();
}

// --- 5. SENSOR TELEMETRY TASK ---
void temp_sensor_task(void *pvParameter) {
    float simulated_temp = 20.0; 

    while(1) {
        simulated_temp += 0.5; 
        if (simulated_temp > 35.0) {
            simulated_temp = 20.0; 
        }

        latest_temperature = (int16_t)(simulated_temp * 100);

        if (temp_handle != 0) {
            ble_gatts_chr_updated(temp_handle);
            ESP_LOGI("SENSOR", "Sent Notification: %.2f °C", simulated_temp);
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// --- 6. MAIN ENTRY POINT ---
void app_main(void) {
    // Initialize NVS Flash
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize NimBLE
    nimble_port_init();

    // Set Device Name & Sync Callback
    ble_svc_gap_device_name_set("ESP32_Temp");
    ble_hs_cfg.sync_cb = ble_app_on_sync;

    // Load the GATT Table
    ble_gatts_count_cfg(gatt_svr_svcs);
    ble_gatts_add_svcs(gatt_svr_svcs);

    // Start Tasks
    nimble_port_freertos_init(ble_host_task);
    xTaskCreate(temp_sensor_task, "Temp_Task", 2048, NULL, 5, NULL);
}
