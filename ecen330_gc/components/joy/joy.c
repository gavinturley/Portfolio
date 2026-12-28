#include "esp_adc/adc_oneshot.h"
#include "joy.h"

#define CALIBRATION_SAMPLES 5

adc_oneshot_unit_handle_t adc1_handle;

static int_fast32_t center_x;
static int_fast32_t center_y;


int32_t joy_init(){
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_6, &config));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_7, &config));

    // Find center
    int32_t total_x = 0, total_y = 0;
    for (int i = 0; i < CALIBRATION_SAMPLES; i++){
        int_fast32_t rx, ry;
        adc_oneshot_read(adc1_handle, ADC_CHANNEL_6, &rx);
        adc_oneshot_read(adc1_handle, ADC_CHANNEL_7, &ry);

        total_x += rx;
        total_y += ry;
    }

    center_x = total_x / CALIBRATION_SAMPLES;
    center_y = total_y / CALIBRATION_SAMPLES;

    return 0;
}

int32_t joy_deinit(){
    if (adc1_handle != NULL){
        ESP_ERROR_CHECK(adc_oneshot_del_unit(adc1_handle));
        return 0;
    }
    return 1;
}

void joy_get_displacement(int32_t *dcx, int32_t *dcy){
    int_fast32_t rx, ry;
    adc_oneshot_read(adc1_handle, ADC_CHANNEL_6, &rx);
    adc_oneshot_read(adc1_handle, ADC_CHANNEL_7, &ry);

    *dcx = rx - center_x;
    *dcy = ry - center_y;
}