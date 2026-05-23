/**
 ****************************************************************************************************
 * @file        ad7124.c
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
 * Communication Protocol:
 * - Reset: 64 SCLK cycles with DIN=1 and CS=0
 * - Read ID: Write 0x45 to COMM register, read 1 byte
 * - Read Data: Write 0x42 to COMM register, read 3 bytes (24-bit)
 * - Write Register: Write register address + W-bit, then data bytes
 *
 ****************************************************************************************************
 */

#include "./AD7124/ad7124.h"
#include "./BSP/SPI/spi.h"

#define AD7124_COMM_REG_WEN_BIT             7
#define AD7124_COMM_REG_RW_BIT               6
#define AD7124_COMM_REG_CRC_BIT              5
#define AD7124_COMM_REG_CONT_READ_BIT        4
#define AD7124_COMM_REG_STATUS_BIT           3
#define AD7124_COMM_REG_REG_ADDR_OFFSET      0
#define AD7124_COMM_REG_REG_ADDR_MASK        0x1F

#define AD7124_ADC_MODE_CONTINUOUS           0x01
#define AD7124_ADC_MODE_SINGLE               0x02
#define AD7124_ADC_MODE_STANDBY              0x03
#define AD7124_ADC_MODE_PWR_DOWN             0x04
#define AD7124_ADC_MODE_IDLE                 0x05
#define AD7124_ADC_MODE_CAL_INT_ZERO         0x06
#define AD7124_ADC_MODE_CAL_INT_FULL         0x07
#define AD7124_ADC_MODE_CAL_SYS_ZERO          0x09
#define AD7124_ADC_MODE_CAL_SYS_FULL          0x0A

#define AD7124_CLK_INTERNAL                   0x00
#define AD7124_CLK_EXTERNAL                  0x01
#define AD7124_CLK_INTERNAL_DIV2             0x02
#define AD7124_CLK_EXTERNAL_DIV2             0x03

extern SPI_HandleTypeDef g_spi1_handler;

static const uint8_t ad7124_channel_reg_addr[16] = {
    0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
    0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18
};

static void ad7124_delay(uint16_t delay_cnt)
{
    uint16_t i;
    for(i = 0; i < delay_cnt; i++)
    {
        __NOP();
    }
}

static uint8_t ad7124_spi_read_write_byte(uint8_t txdata)
{
    return spi1_read_write_byte(txdata);
}

static void ad7124_spi_write_byte(uint8_t txdata)
{
    spi1_read_write_byte(txdata);
}

static uint8_t ad7124_spi_read_byte(void)
{
    return spi1_read_write_byte(0xFF);
}

void ad7124_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
    uint16_t adc_ctrl;

    AD7124_CS_CLK_ENABLE();

    gpio_init_struct.Pin = AD7124_CS_PIN;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init_struct.Pull = GPIO_PULLUP;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(AD7124_CS_PORT, &gpio_init_struct);

    AD7124_CS_H();
    spi1_init();
    spi1_set_speed(1);
    ad7124_reset();

    adc_ctrl = 0;
    adc_ctrl |= (AD7124_CLK_INTERNAL << AD7124_ADC_CTRL_CLK_SEL_OFFSET);
    adc_ctrl |= (1 << AD7124_ADC_CTRL_REF_EN_OFFSET);
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);
}

void ad7124_reset(void)
{
    uint8_t i;
    AD7124_CS_L();
    for(i = 0; i < 9; i++)
    {
        ad7124_spi_write_byte(0xFF);
    }
    ad7124_delay(60);
    AD7124_CS_H();
}

uint8_t ad7124_read_id(void)
{
    uint8_t id;
    AD7124_CS_L();
    ad7124_spi_write_byte(AD7124_REG_ID | AD7124_COMM_REG_READ);
    id = ad7124_spi_read_byte();
    AD7124_CS_H();
    return id;
}

uint8_t ad7124_read_status(void)
{
    uint8_t status;
    AD7124_CS_L();
    ad7124_spi_write_byte(AD7124_REG_STATUS | AD7124_COMM_REG_READ);
    status = ad7124_spi_read_byte();
    AD7124_CS_H();
    return status;
}

uint8_t ad7124_wait_for_ready(void)
{
    uint32_t timeout = AD7124_TIMEOUT;
    uint8_t status;

    while(timeout > 0)
    {
        status = ad7124_read_status();  /* 读取ADC状态寄存器，检查转换是否完成 */
        if((status & (1 << AD7124_STATUS_RDY_OFFSET)) == 0)
        {
            return 0;
        }
        timeout--;
        ad7124_delay(100);
    }
    return 1;
}

uint32_t ad7124_read_data(void)
{
    uint32_t data = 0;
    uint8_t byte;

    AD7124_CS_L();
    ad7124_spi_write_byte(AD7124_REG_DATA | AD7124_COMM_REG_READ);

    byte = ad7124_spi_read_byte();
    data = byte << 16;

    byte = ad7124_spi_read_byte();
    data |= byte << 8;

    byte = ad7124_spi_read_byte();
    data |= byte;

    AD7124_CS_H();
    return data;
}

void ad7124_write_register(uint8_t reg, uint32_t value, uint8_t size)
{
    uint8_t i;
    uint8_t comm_byte = reg & (~AD7124_COMM_REG_READ);

    AD7124_CS_L();
    ad7124_spi_write_byte(comm_byte);

    for(i = size; i > 0; i--)
    {
        ad7124_spi_write_byte((value >> ((i - 1) * 8)) & 0xFF);
    }

    AD7124_CS_H();
}

uint32_t ad7124_read_register(uint8_t reg, uint8_t size)
{
    uint32_t value = 0;
    uint8_t i;
    uint8_t comm_byte = reg | AD7124_COMM_REG_READ;

    AD7124_CS_L();
    ad7124_spi_write_byte(comm_byte);

    for(i = size; i > 0; i--)
    {
        value |= ad7124_spi_read_byte() << ((i - 1) * 8);
    }

    AD7124_CS_H();
    return value;
}

void ad7124_set_power_mode(AD7124_Power_Mode mode)
{
    uint16_t adc_ctrl;

    adc_ctrl = ad7124_read_register(AD7124_REG_ADC_CONTROL, 2);
    adc_ctrl &= ~(AD7124_ADC_CTRL_PWR_MODE_MASK << AD7124_ADC_CTRL_PWR_MODE_OFFSET);
    adc_ctrl |= (mode & AD7124_ADC_CTRL_PWR_MODE_MASK) << AD7124_ADC_CTRL_PWR_MODE_OFFSET;
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);
}

void ad7124_configure_channel(uint8_t channel, AD7124_Channel_Config *config)
{
    uint16_t ch_reg;

    if(channel >= AD7124_CHANNEL_NUM)
    {
        return;
    }

    ch_reg = 0;
    ch_reg |= ((config->channel_enable & AD7124_CHANNEL_REG_CH_ENABLE_MASK) << AD7124_CHANNEL_REG_CH_ENABLE_OFFSET);
    ch_reg |= ((config->setup & AD7124_CHANNEL_REG_SETUP_MASK) << AD7124_CHANNEL_REG_SETUP_OFFSET);
    ch_reg |= ((config->positive_input & AD7124_CHANNEL_REG_AINP_MASK) << AD7124_CHANNEL_REG_AINP_OFFSET);
    ch_reg |= ((config->negative_input & AD7124_CHANNEL_REG_AINM_MASK) << AD7124_CHANNEL_REG_AINM_OFFSET);

    ad7124_write_register(ad7124_channel_reg_addr[channel], ch_reg, 2);
}

void ad7124_configure_setup(uint8_t setup, AD7124_Config *config)
{
    uint32_t cfg_reg = 0;
    uint8_t reg_addr;

    if(setup >= AD7124_CONFIG_SETUP_NUM)
    {
        return;
    }

    reg_addr = 0x19 + setup;

    cfg_reg |= ((config->gain & AD7124_CONFIG_REG_GAIN_MASK) << AD7124_CONFIG_REG_GAIN_OFFSET);
    cfg_reg |= ((config->buffered & AD7124_CONFIG_REG_BUFFER_MASK) << AD7124_CONFIG_REG_BUFFER_OFFSET);
    cfg_reg |= ((config->ref_buffered & AD7124_CONFIG_REG_REF_BUFFER_MASK) << AD7124_CONFIG_REG_REF_BUFFER_OFFSET);
    cfg_reg |= ((config->burnout_currents & AD7124_CONFIG_REG_BURNOUT_MASK) << AD7124_CONFIG_REG_BURNOUT_OFFSET);
    cfg_reg |= ((config->filter_type & AD7124_CONFIG_REG_FILTER_MASK) << AD7124_CONFIG_REG_FILTER_OFFSET);
    cfg_reg |= ((config->output_data_rate & AD7124_CONFIG_REG_ODR_MASK) << AD7124_CONFIG_REG_ODR_OFFSET);

    ad7124_write_register(reg_addr, cfg_reg, 2);
}

void ad7124_enable_channel(uint8_t channel)
{
    uint16_t ch_reg;

    if(channel >= AD7124_CHANNEL_NUM)
    {
        return;
    }

    ch_reg = ad7124_read_register(ad7124_channel_reg_addr[channel], 2);
    ch_reg |= (1 << AD7124_CHANNEL_REG_CH_ENABLE_OFFSET);
    ad7124_write_register(ad7124_channel_reg_addr[channel], ch_reg, 2);
}

void ad7124_disable_channel(uint8_t channel)
{
    uint16_t ch_reg;

    if(channel >= AD7124_CHANNEL_NUM)
    {
        return;
    }

    ch_reg = ad7124_read_register(ad7124_channel_reg_addr[channel], 2);
    ch_reg &= ~(1 << AD7124_CHANNEL_REG_CH_ENABLE_OFFSET);
    ad7124_write_register(ad7124_channel_reg_addr[channel], ch_reg, 2);
}

void ad7124_start_single_conversion(void)
{
    uint16_t adc_ctrl;

    adc_ctrl = ad7124_read_register(AD7124_REG_ADC_CONTROL, 2);
    adc_ctrl &= ~((AD7124_ADC_CTRL_MODE_MASK) << AD7124_ADC_CTRL_MODE_OFFSET);
    adc_ctrl |= (AD7124_ADC_MODE_SINGLE << AD7124_ADC_CTRL_MODE_OFFSET);
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);
}

void ad7124_start_continuous_conversion(void)
{
    uint16_t adc_ctrl;

    adc_ctrl = ad7124_read_register(AD7124_REG_ADC_CONTROL, 2);
    adc_ctrl &= ~((AD7124_ADC_CTRL_MODE_MASK) << AD7124_ADC_CTRL_MODE_OFFSET);
    adc_ctrl |= (AD7124_ADC_MODE_CONTINUOUS << AD7124_ADC_CTRL_MODE_OFFSET);
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);
}

int32_t ad7124_get_single_conversion(void)
{
    uint32_t timeout = AD7124_TIMEOUT;
    uint32_t raw_data;

    ad7124_start_single_conversion();

    while(timeout > 0)
    {
        if(ad7124_wait_for_ready() == 0)
        {
            raw_data = ad7124_read_data();
            if(raw_data & 0x800000)
            {
                return raw_data - 0x1000000;
            }
            return raw_data;
        }
        timeout--;
        ad7124_delay(100);
    }
    return 0x80000000;
}

void ad7124_calibrate(uint8_t channel, uint8_t setup)
{
    uint16_t adc_ctrl;
    uint16_t mode;

    if(channel >= AD7124_CHANNEL_NUM || setup >= AD7124_CONFIG_SETUP_NUM)
    {
        return;
    }

    ad7124_enable_channel(channel);
    ad7124_delay(100);

    mode = AD7124_ADC_MODE_CAL_SYS_ZERO;
    adc_ctrl = ad7124_read_register(AD7124_REG_ADC_CONTROL, 2);
    adc_ctrl &= ~((AD7124_ADC_CTRL_MODE_MASK) << AD7124_ADC_CTRL_MODE_OFFSET);
    adc_ctrl |= (mode << AD7124_ADC_CTRL_MODE_OFFSET);
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);

    ad7124_wait_for_ready();

    mode = AD7124_ADC_MODE_CAL_SYS_FULL;
    adc_ctrl = ad7124_read_register(AD7124_REG_ADC_CONTROL, 2);
    adc_ctrl &= ~((AD7124_ADC_CTRL_MODE_MASK) << AD7124_ADC_CTRL_MODE_OFFSET);
    adc_ctrl |= (mode << AD7124_ADC_CTRL_MODE_OFFSET);
    ad7124_write_register(AD7124_REG_ADC_CONTROL, adc_ctrl, 2);

    ad7124_wait_for_ready();
}

uint8_t ad7124_check_error(void)
{
    uint32_t error_reg;

    error_reg = ad7124_read_register(AD7124_REG_ERROR, 3);
    if(error_reg != 0)
    {
        return 1;
    }
    return 0;
}

uint8_t ad7124_self_check(void)
{
    uint8_t id;

    id = ad7124_read_id();
    if(id != AD7124_ID_VALUE)
    {
        return 1;
    }

    if(ad7124_check_error() != 0)
    {
        return 2;
    }

    return 0;
}
