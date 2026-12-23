/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "sdkconfig.h"

#if CONFIG_ESP_BOARD_DEV_CUSTOM_SUPPORT && __has_include("gen_board_device_custom.h") && __has_include("driver/twai.h")
#include "driver/twai.h"
#include "esp_err.h"
#include "dev_custom.h"
#include "gen_board_device_custom.h"

static int can_bus_init(void *config, int config_size, void **device_handle)
{
    if (config == NULL || config_size != sizeof(dev_custom_can_bus_config_t) || device_handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *device_handle = NULL;
    const dev_custom_can_bus_config_t *cfg = config;
    if (cfg->bitrate != 500000) {
        return ESP_ERR_NOT_SUPPORTED;
    }

    const twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(cfg->tx_gpio_num, cfg->rx_gpio_num, TWAI_MODE_NORMAL);
    const twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
    const twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    twai_handle_t handle = NULL;
    esp_err_t err = twai_driver_install_v2(&general, &timing, &filter, &handle);
    if (err != ESP_OK) {
        return err;
    }
    err = twai_start_v2(handle);
    if (err != ESP_OK) {
        esp_err_t cleanup_err = twai_driver_uninstall_v2(handle);
        if (cleanup_err != ESP_OK) {
            // Keep ownership visible to BMGR so deinit can retry cleanup.
            *device_handle = handle;
            return cleanup_err;
        }
        return err;
    }
    *device_handle = handle;
    return ESP_OK;
}

static int can_bus_deinit(void *device_handle)
{
    esp_err_t err = twai_stop_v2(device_handle);
    // Uninstall also accepts a stopped or bus-off controller.
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }
    return twai_driver_uninstall_v2(device_handle);
}

CUSTOM_DEVICE_IMPLEMENT(can_bus, can_bus_init, can_bus_deinit);
#endif
