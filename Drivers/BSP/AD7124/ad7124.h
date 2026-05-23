/**
 ****************************************************************************************************
 * @file        ad7124.h
 * @author      AD7124 Driver
 * @version     V1.0
 * @date        2026-05-01
 * @brief       AD7124-8 24-bit Sigma-Delta ADC driver based on HAL SPI
 ****************************************************************************************************
 * @attention
 *
 * Chip: AD7124-8 (8-channel, Low Noise, Low Power, 24-Bit Sigma-Delta ADC)
 * Interface: SPI (3-wire/4-wire)
 * Clock Polarity: HIGH (CPOL=1)
 * Clock Phase: 2Edge (CPHA=1)
 * Data Size: 8-bit
 * First Bit: MSB
 *
 ****************************************************************************************************
 */

#ifndef __AD7124_H
#define __AD7124_H

#include "./SYSTEM/sys/sys.h"

#define AD7124_CS_PORT                      GPIOB
#define AD7124_CS_PIN                       GPIO_PIN_12
#define AD7124_CS_CLK_ENABLE()              do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

#define AD7124_CS_L()                       HAL_GPIO_WritePin(AD7124_CS_PORT, AD7124_CS_PIN, GPIO_PIN_RESET)
#define AD7124_CS_H()                       HAL_GPIO_WritePin(AD7124_CS_PORT, AD7124_CS_PIN, GPIO_PIN_SET)

typedef enum
{
    AD7124_LOW_POWER = 0,
    AD7124_MID_POWER = 1,
    AD7124_FULL_POWER = 2
} AD7124_Power_Mode;

typedef enum
{
    AD7124_GAIN_1 = 0,
    AD7124_GAIN_2 = 1,
    AD7124_GAIN_4 = 2,
    AD7124_GAIN_8 = 3,
    AD7124_GAIN_16 = 4,
    AD7124_GAIN_32 = 5,
    AD7124_GAIN_64 = 6,
    AD7124_GAIN_128 = 7
} AD7124_Gain;

typedef enum
{
    AD7124_FILTER_SINC4 = 0,
    AD7124_FILTER_SINC4_SINC3 = 1,
    AD7124_FILTER_SINC3 = 2,
    AD7124_FILTER_FIR = 3,
    AD7124_FILTER_SINC4_FIR = 4
} AD7124_Filter_Type;

typedef enum
{
    AD7124_OUTPUT_DATA_RATE_9_38_SPS = 0,
    AD7124_OUTPUT_DATA_RATE_19_2_SPS = 1,
    AD7124_OUTPUT_DATA_RATE_38_4_SPS = 2,
    AD7124_OUTPUT_DATA_RATE_57_6_SPS = 3,
    AD7124_OUTPUT_DATA_RATE_96_SPS = 4,
    AD7124_OUTPUT_DATA_RATE_192_SPS = 5,
    AD7124_OUTPUT_DATA_RATE_384_SPS = 6,
    AD7124_OUTPUT_DATA_RATE_768_SPS = 7
} AD7124_Output_Data_Rate;

typedef struct
{
    AD7124_Power_Mode power_mode;
    AD7124_Gain gain;
    AD7124_Filter_Type filter_type;
    uint8_t output_data_rate;
    uint8_t buffered;
    uint8_t ref_buffered;
    uint8_t burnout_currents;
    uint8_t bias_voltage;
} AD7124_Config;

typedef struct
{
    uint8_t channel_enable;
    uint8_t setup;
    uint8_t positive_input;
    uint8_t negative_input;
} AD7124_Channel_Config;

#define AD7124_REG_COMMUNICATIONS           0x00
#define AD7124_REG_STATUS                   0x00
#define AD7124_REG_ADC_CONTROL              0x01
#define AD7124_REG_DATA                     0x02
#define AD7124_REG_IO_CONTROL_1             0x03
#define AD7124_REG_IO_CONTROL_2             0x04
#define AD7124_REG_ID                       0x05
#define AD7124_REG_ERROR                    0x06
#define AD7124_REG_ERROR_EN                 0x07
#define AD7124_REG_CHANNEL_BASE             0x09

#define AD7124_COMM_REG_READ                0x40
#define AD7124_COMM_REG_WRITE               0x00
#define AD7124_COMM_REG_CREAD               0x40

#define AD7124_ADC_CTRL_PWR_MODE_OFFSET    0
#define AD7124_ADC_CTRL_PWR_MODE_MASK       0x03
#define AD7124_ADC_CTRL_MODE_OFFSET         2
#define AD7124_ADC_CTRL_MODE_MASK           0x0F
#define AD7124_ADC_CTRL_CLK_SEL_OFFSET      6
#define AD7124_ADC_CTRL_CLK_SEL_MASK        0x03
#define AD7124_ADC_CTRL_REF_EN_OFFSET       8
#define AD7124_ADC_CTRL_REF_EN_MASK         0x01
#define AD7124_ADC_CTRL_DOUT_RDY_DEL_OFFSET 9
#define AD7124_ADC_CTRL_DOUT_RDY_DEL_MASK   0x01
#define AD7124_ADC_CTRL_CONT_READ_OFFSET    10
#define AD7124_ADC_CTRL_CONT_READ_MASK      0x01
#define AD7124_ADC_CTRL_DATA_STATUS_OFFSET  11
#define AD7124_ADC_CTRL_DATA_STATUS_MASK     0x01

#define AD7124_STATUS_RDY_OFFSET            7
#define AD7124_STATUS_RDY_MASK              0x01
#define AD7124_STATUS_ERROR_OFFSET          6
#define AD7124_STATUS_ERROR_MASK            0x01
#define AD7124_STATUS_CHANNEL_OFFSET        0
#define AD7124_STATUS_CHANNEL_MASK          0x0F

#define AD7124_CHANNEL_REG_CH_ENABLE_OFFSET  0
#define AD7124_CHANNEL_REG_CH_ENABLE_MASK    0x01
#define AD7124_CHANNEL_REG_SETUP_OFFSET      1
#define AD7124_CHANNEL_REG_SETUP_MASK        0x07
#define AD7124_CHANNEL_REG_AINP_OFFSET       5
#define AD7124_CHANNEL_REG_AINP_MASK         0x0F
#define AD7124_CHANNEL_REG_AINM_OFFSET       9
#define AD7124_CHANNEL_REG_AINM_MASK          0x0F

#define AD7124_CONFIG_REG_GAIN_OFFSET        0
#define AD7124_CONFIG_REG_GAIN_MASK          0x07
#define AD7124_CONFIG_REG_GAIN_BIT_OFFSET    0
#define AD7124_CONFIG_REG_BUFFER_OFFSET       3
#define AD7124_CONFIG_REG_BUFFER_MASK         0x01
#define AD7124_CONFIG_REG_REF_BUFFER_OFFSET   4
#define AD7124_CONFIG_REG_REF_BUFFER_MASK     0x03
#define AD7124_CONFIG_REG_BURNOUT_OFFSET      6
#define AD7124_CONFIG_REG_BURNOUT_MASK       0x01
#define AD7124_CONFIG_REG_FILTER_OFFSET       8
#define AD7124_CONFIG_REG_FILTER_MASK         0x07
#define AD7124_CONFIG_REG_FIR_LENGTH_OFFSET   11
#define AD7124_CONFIG_REG_FIR_LENGTH_MASK     0x03
#define AD7124_CONFIG_REG_ODR_OFFSET         12
#define AD7124_CONFIG_REG_ODR_MASK           0x0F

#define AD7124_IO_CTRL_1_PDSW_OFFSET        0
#define AD7124_IO_CTRL_1_PDSW_MASK          0x01
#define AD7124_IO_CTRL_1_EXCITATION_OFFSET   2
#define AD7124_IO_CTRL_1_EXCITATION_MASK     0x03
#define AD7124_IO_CTRL_1_EXCITATION_CURRENT  3
#define AD7124_IO_CTRL_1_BIAS0_OFFSET        4
#define AD7124_IO_CTRL_1_BIAS0_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS0_VOLTAGE       5
#define AD7124_IO_CTRL_1_BIAS1_OFFSET        6
#define AD7124_IO_CTRL_1_BIAS1_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS2_OFFSET        8
#define AD7124_IO_CTRL_1_BIAS2_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS3_OFFSET        10
#define AD7124_IO_CTRL_1_BIAS3_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS4_OFFSET        12
#define AD7124_IO_CTRL_1_BIAS4_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS5_OFFSET        14
#define AD7124_IO_CTRL_1_BIAS5_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS6_OFFSET        16
#define AD7124_IO_CTRL_1_BIAS6_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS7_OFFSET        18
#define AD7124_IO_CTRL_1_BIAS7_MASK         0x01
#define AD7124_IO_CTRL_1_BIAS_VBIAS_OFFSET   20
#define AD7124_IO_CTRL_1_BIAS_VBIAS_MASK      0x01
#define AD7124_IO_CTRL_1_REF_DET_OFFSET      22
#define AD7124_IO_CTRL_1_REF_DET_MASK        0x01

#define AD7124_IO_CTRL_2_GPIO_MODE_OFFSET    0
#define AD7124_IO_CTRL_2_GPIO_MODE_MASK       0x03
#define AD7124_IO_CTRL_2_GPO0_LEVEL_OFFSET    2
#define AD7124_IO_CTRL_2_GPO0_LEVEL_MASK     0x01
#define AD7124_IO_CTRL_2_GPO1_LEVEL_OFFSET    3
#define AD7124_IO_CTRL_2_GPO1_LEVEL_MASK     0x01
#define AD7124_IO_CTRL_2_GPO2_LEVEL_OFFSET    4
#define AD7124_IO_CTRL_2_GPO2_LEVEL_MASK     0x01
#define AD7124_IO_CTRL_2_GPO3_LEVEL_OFFSET    5
#define AD7124_IO_CTRL_2_GPO3_LEVEL_MASK     0x01
#define AD7124_IO_CTRL_2_GPOCON_OFFSET        6
#define AD7124_IO_CTRL_2_GPOCON_MASK         0x01
#define AD7124_IO_CTRL_2_SYNC_MODE_OFFSET     8
#define AD7124_IO_CTRL_2_SYNC_MODE_MASK      0x01
#define AD7124_IO_CTRL_2_SCLK_DIV_OFFSET     10
#define AD7124_IO_CTRL_2_SCLK_DIV_MASK       0x01
#define AD7124_IO_CTRL_2_REF_SELECT_OFFSET   11
#define AD7124_IO_CTRL_2_REF_SELECT_MASK     0x03

#define AD7124_CONFIG_SETUP_NUM              8
#define AD7124_CHANNEL_NUM                   16
#define AD7124_ID_VALUE                      0x32

#define AD7124_TIMEOUT                       1000

void ad7124_init(void);
void ad7124_reset(void);
uint8_t ad7124_read_id(void);
uint8_t ad7124_read_status(void);
uint8_t ad7124_wait_for_ready(void);
uint32_t ad7124_read_data(void);
void ad7124_write_register(uint8_t reg, uint32_t value, uint8_t size);
uint32_t ad7124_read_register(uint8_t reg, uint8_t size);
void ad7124_set_power_mode(AD7124_Power_Mode mode);
void ad7124_configure_channel(uint8_t channel, AD7124_Channel_Config *config);
void ad7124_configure_setup(uint8_t setup, AD7124_Config *config);
void ad7124_enable_channel(uint8_t channel);
void ad7124_disable_channel(uint8_t channel);
void ad7124_start_single_conversion(void);
void ad7124_start_continuous_conversion(void);
int32_t ad7124_get_single_conversion(void);
void ad7124_calibrate(uint8_t channel, uint8_t setup);
uint8_t ad7124_check_error(void);
uint8_t ad7124_self_check(void);

#endif