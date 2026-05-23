/**
 ****************************************************************************************************
 * @file        ad7124_example.c
 * @author      AD7124 Driver Example
 * @version     V1.0
 * @date        2026-05-01
 * @brief       AD7124-8 usage examples
 ****************************************************************************************************
 * @attention
 *
 * This file provides example code for using the AD7124-8 ADC driver.
 *
 ****************************************************************************************************
 */

#include "./AD7124/ad7124.h"

AD7124_Config ad7124_default_config(void)
{
    AD7124_Config config;
    config.power_mode = AD7124_FULL_POWER;
    config.gain = AD7124_GAIN_1;
    config.filter_type = AD7124_FILTER_SINC4;
    config.output_data_rate = AD7124_OUTPUT_DATA_RATE_960_SPS;
    config.buffered = 1;
    config.ref_buffered = 1;
    config.burnout_currents = 0;
    config.bias_voltage = 0;
    return config;
}

AD7124_Channel_Config ad7124_default_channel_config(void)
{
    AD7124_Channel_Config config;
    config.channel_enable = 1;
    config.setup = 0;
    config.positive_input = 0;
    config.negative_input = 1;
    return config;
}

void ad7124_basic_init_example(void)
{
    AD7124_Config config;
    AD7124_Channel_Config ch_config;

    ad7124_init();

    if(ad7124_self_check() != 0)
    {
        while(1);
    }

    config = ad7124_default_config();
    ad7124_configure_setup(0, &config);

    ch_config = ad7124_default_channel_config();
    ad7124_configure_channel(0, &ch_config);
}

void ad7124_single_conversion_example(void)
{
    int32_t adc_value;

    ad7124_basic_init_example();

    adc_value = ad7124_get_single_conversion();

    if(adc_value == 0x80000000)
    {
    }
    else
    {
    }
}

void ad7124_continuous_conversion_example(void)
{
    uint32_t adc_value;

    ad7124_basic_init_example();

    ad7124_start_continuous_conversion();

    while(1)
    {
        if(ad7124_wait_for_ready() == 0)
        {
            adc_value = ad7124_read_data();
        }
    }
}

void ad7124_continuous_conversion_with_channel_example(void)
{
    uint32_t raw_data;
    uint8_t channel;
    uint32_t adc_value;
    uint16_t adc_ctrl;
    AD7124_Config config;
    AD7124_Channel_Config ch_config;

    ad7124_init();

    if(ad7124_self_check() != 0)
    {
        while(1);
    }

    config = ad7124_default_config();
    ad7124_configure_setup(0, &config);

    ch_config.channel_enable = 1;
    ch_config.setup = 0;
    ch_config.positive_input = 0;
    ch_config.negative_input = 1;
    ad7124_configure_channel(0, &ch_config);

    ch_config.channel_enable = 1;
    ch_config.setup = 0;
    ch_config.positive_input = 2;
    ch_config.negative_input = 3;
    ad7124_configure_channel(1, &ch_config);

    adc_ctrl = ad7124_read_register(AD7124_REG_ADC_CONTROL, 2);
    adc_ctrl |= (1 << AD7124_ADC_CTRL_DATA_STATUS_OFFSET);
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);

    ad7124_start_continuous_conversion();

    while(1)
    {
        if(ad7124_wait_for_ready() == 0)
        {
            raw_data = ad7124_read_register(AD7124_REG_DATA, 4);

            channel = (raw_data >> 24) & 0x0F;

            adc_value = raw_data & 0xFFFFFF;

            if(adc_value & 0x800000)
            {
                int32_t signed_value = adc_value - 0x1000000;
            }
            else
            {
            }
        }
    }
}

void ad7124_single_ended_16ch_example(void)
{
    uint32_t raw_data;
    uint8_t channel;
    uint32_t adc_value;
    uint16_t adc_ctrl;
    AD7124_Config config;
    AD7124_Channel_Config ch_config;
    int32_t adc_results[16] = {0};
    uint8_t i;

    ad7124_init();

    if(ad7124_self_check() != 0)
    {
        while(1);
    }

    config.power_mode = AD7124_FULL_POWER;
    config.gain = AD7124_GAIN_1;
    config.filter_type = AD7124_FILTER_SINC4;
    config.output_data_rate = AD7124_OUTPUT_DATA_RATE_960_SPS;
    config.buffered = 1;
    config.ref_buffered = 1;
    config.burnout_currents = 0;
    config.bias_voltage = 0;
    ad7124_configure_setup(0, &config);

    for(i = 0; i < 16; i++)
    {
        ch_config.channel_enable = (i < 8) ? 1 : 0;
        ch_config.setup = 0;
        ch_config.positive_input = i;
        ch_config.negative_input = 0x1F;
        ad7124_configure_channel(i, &ch_config);
    }

    adc_ctrl = ad7124_read_register(AD7124_REG_ADC_CONTROL, 2);
    adc_ctrl |= (1 << AD7124_ADC_CTRL_DATA_STATUS_OFFSET);
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);

    ad7124_start_continuous_conversion();

    while(1)
    {
        if(ad7124_wait_for_ready() == 0)
        {
            raw_data = ad7124_read_register(AD7124_REG_DATA, 4);

            channel = (raw_data >> 24) & 0x0F;

            adc_value = raw_data & 0xFFFFFF;

            if(adc_value & 0x800000)
            {
                adc_results[channel] = (adc_value - 0x1000000) * 2;
            }
            else
            {
                adc_results[channel] = adc_value * 2;
            }
        }
    }
}

void ad7124_differential_input_example(uint8_t channel)
{
    AD7124_Config config;
    AD7124_Channel_Config ch_config;

    ad7124_init();

    config = ad7124_default_config();
    config.gain = AD7124_GAIN_128;
    ad7124_configure_setup(0, &config);

    ch_config.channel_enable = 1;
    ch_config.setup = 0;
    ch_config.positive_input = channel * 2;
    ch_config.negative_input = channel * 2 + 1;
    ad7124_configure_channel(0, &ch_config);

    ad7124_calibrate(0, 0);
}

void ad7124_temperature_sensor_example(void)
{
    AD7124_Config config;
    AD7124_Channel_Config ch_config;

    ad7124_init();

    config = ad7124_default_config();
    config.gain = AD7124_GAIN_1;
    ad7124_configure_setup(0, &config);

    ch_config.channel_enable = 1;
    ch_config.setup = 0;
    ch_config.positive_input = 16;
    ch_config.negative_input = 17;
    ad7124_configure_channel(0, &ch_config);

    ad7124_calibrate(0, 0);
}
