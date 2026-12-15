#include "bsp_bq7692.h"
#include "bsp_bq7692_reg.h"

static RegisterGroup reg_group;
float gain_mv = 0;
uint8_t offset_mv = 0;
float cell_voltage_v[5] = {0.0};

static uint8_t crc8(uint8_t *data, uint16_t len);
static bq6283_status_e bsp_bq7692_write_reg(uint8_t regaddr, uint8_t data);
static bq6283_status_e bsp_bq7692_read_regs(uint8_t regaddr, uint8_t reg_num, uint8_t *buffer);


void bsp_bq7692_normalmode(void)
{
    // 上电 BQ7692 默认SHIP模式
    HAL_GPIO_WritePin(BQ7692_TS1_GPIO_Port, BQ7692_TS1_Pin, GPIO_PIN_SET);
    // 根据手册需要拉高一段时间
    vTaskDelay(4);
    HAL_GPIO_WritePin(BQ7692_TS1_GPIO_Port, BQ7692_TS1_Pin, GPIO_PIN_SET);
    vTaskDelay(300);
}
 
void bsp_bq7692_shipmode(void)
{
    reg_group.SysCtrl1.SysCtrl1Bit.SHUT_A = 0;
    reg_group.SysCtrl1.SysCtrl1Bit.SHUT_B = 0;
    bsp_bq7692_write_reg(BQ_SYS_CTRL1, reg_group.SysCtrl1.SysCtrl1Byte);
 
    reg_group.SysCtrl1.SysCtrl1Bit.SHUT_A = 0;
    reg_group.SysCtrl1.SysCtrl1Bit.SHUT_B = 1;
    bsp_bq7692_write_reg(BQ_SYS_CTRL1, reg_group.SysCtrl1.SysCtrl1Byte);

    reg_group.SysCtrl1.SysCtrl1Bit.SHUT_A = 1;
    reg_group.SysCtrl1.SysCtrl1Bit.SHUT_B = 0;
    bsp_bq7692_write_reg(BQ_SYS_CTRL1, reg_group.SysCtrl1.SysCtrl1Byte);
}

void bsp_bq7692_loadgain(void)
{
    uint8_t gain_34  = 0;
    uint8_t gain_012 = 0;

    bsp_bq7692_read_regs(BQ_ADCGAIN1, 1, &gain_34);
    bsp_bq7692_read_regs(BQ_ADCGAIN2, 1, &gain_012);

    uint8_t gain_reg_value = (gain_012 >> 5) | ((gain_34 & 0x0c) << 1);
    gain_mv = (gain_reg_value + 365) / 1000.0f;
}

void bsp_bq7692_loadoffset(void)
{
    bsp_bq7692_read_regs(BQ_ADCOFFSET, 1, &offset_mv);
}

void bsp_bq7692_read_cellvoltage(void)
{
    uint8_t temp_buffer[10] = {0};
    bsp_bq7692_read_regs(BQ_VC1_HI, 10, temp_buffer);
    for (uint8_t i = 0; i < 5; i++)
    {
        uint16_t temp_adc = 0;
        temp_adc = ((temp_buffer[2 * i]  & 0x3f)<< 8) | temp_buffer[2 * i + 1];
        cell_voltage_v[i] = (temp_adc * gain_mv + gain_mv) / 1000.0f;
    }
}


void bsp_bq7692_config(void)
{
    // 使能ADC 和 温度读取， 启用外部温度源
    reg_group.SysCtrl1.SysCtrl1Byte = 0x00;
    reg_group.SysCtrl1.SysCtrl1Bit.ADC_EN = 1;      // Enable voltage and temperature ADC readings (also enables OV protection)
    reg_group.SysCtrl1.SysCtrl1Bit.TEMP_SEL = 1;    // TSx_HI selected
    bsp_bq7692_write_reg(BQ_SYS_CTRL1, reg_group.SysCtrl1.SysCtrl1Byte);

    // 开启过载，欠压等保护的延迟， 库伦计算一直开启，放电和充电功能全部打开
    reg_group.SysCtrl2.SysCtrl2Byte = 0x00;
    reg_group.SysCtrl2.SysCtrl2Bit.DELAY_DIS = 0;   // Normal delay settings
    reg_group.SysCtrl2.SysCtrl2Bit.CC_EN = 1;       // Enable CC continuous readings and ignore [CC_ONESHOT] state
    reg_group.SysCtrl2.SysCtrl2Bit.DSG_ON = 1;      // DSG is on.
    reg_group.SysCtrl2.SysCtrl2Bit.CHG_ON = 1;      // CHG is on.
    bsp_bq7692_write_reg(BQ_SYS_CTRL2, reg_group.SysCtrl2.SysCtrl2Byte);

    // 配置过载保护
    reg_group.Protect1.Protect1Byte = 0x00;
    reg_group.Protect1.Protect1Bit.RSNS = 1;                            // OCD and SCD thresholds at upper input range
    reg_group.Protect1.Protect1Bit.SCD_DELAY = BMS_SCD_DELAY_200us;     // 200us scd delay
    reg_group.Protect1.Protect1Bit.SCD_THRESH = 0x4;                    // 133mv 需要看RSNS的配置
    bsp_bq7692_write_reg(BQ_PROTECT1, reg_group.Protect1.Protect1Byte);
    
    //  这个场景 假设的是3A额定电流的电机
    /**
     * PROTECT2 (0x07) 配置 = 0x29
     *
     * OCD_D (Bits 6–4) = 0x2 → 40 ms 延时
     *   - 避免启动瞬间过流误触发
     *
     * OCD_T (Bits 3–0) = 0x9 → 13.4 A 阈值 (Rsense=5 mΩ, RSNS=1)
     *   - 额定电流 3A 正常
     *   - 启动电流 6–9A 可通过
     *   - 堵转电流 ≥13A 持续 >40ms 时触发保护
     */
    reg_group.Protect2.Protect2Byte = 0x00;
    reg_group.Protect2.Protect2Bit.OCD_DELAY = BMS_OCD_DELAY_40ms;
    reg_group.Protect2.Protect2Bit.OCD_THRESH = 0x9;
    bsp_bq7692_write_reg(BQ_PROTECT2, reg_group.Protect2.Protect2Byte);

    // 配置过压、欠压保护
    reg_group.Protect3.Protect3Byte = 0x00;
    reg_group.Protect3.Protect3Bit.OV_DELAY = BMS_OV_DELAY_8s;
    reg_group.Protect3.Protect3Bit.UV_DELAY = BMS_UV_DELAY_8s;
    bsp_bq7692_write_reg(BQ_PROTECT3, reg_group.Protect3.Protect3Byte);

    // 配置过载电压
    uint16_t temp_ovtrip = (uint16_t)(OV_VOLATGE * 1000.0 - offset_mv) / gain_mv;
    reg_group.OVTrip = ((temp_ovtrip >> 4) & 0xff);
    bsp_bq7692_write_reg(BQ_OV_TRIP, reg_group.OVTrip);

    // 配置欠压电压
    uint16_t temp_uvtrip = (uint16_t)(UV_VOLATGE * 1000.0 - offset_mv) / gain_mv;
    reg_group.UVTrip = ((temp_uvtrip >> 4) & 0xff);
    bsp_bq7692_write_reg(BQ_UV_TRIP, reg_group.UVTrip);

    // 不知道为什么，手册要求
    bsp_bq7692_write_reg(BQ_CC_CFG, 0x19);
}










static uint8_t crc8(uint8_t *data, uint16_t len)
{
    uint8_t i;
    uint8_t crc = 0; // Initial value
    while (len--)
    {
        crc ^= *data++; // crc ^= *data; data++;
        for (i = 0; i < 8; i++)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }
    return crc;
}

static bq6283_status_e bsp_bq7692_write_reg(uint8_t regaddr, uint8_t data)
{
    bq6283_status_e status = eBQ7692_OK;
    uint8_t temp_crc_buffer[3] = {
        BQ7692_DEV_ADDR_W, 
        regaddr,
        data,
    };
    uint8_t crc = crc8(temp_crc_buffer, 3);
    uint8_t temp_buffer[2] = {data, crc};
    HAL_StatusTypeDef res = HAL_I2C_Mem_Write(&hi2c2, BQ7692_DEV_ADDR, regaddr, I2C_MEMADD_SIZE_8BIT, temp_buffer, 2, 100);
    if (res != HAL_OK)  
        status = eBQ7692_ERR_I2C;

    return status;
}

static bq6283_status_e bsp_bq7692_read_regs(uint8_t regaddr, uint8_t reg_num, uint8_t *buffer)
{
    bq6283_status_e status = eBQ7692_OK;
    uint8_t *temp_read_buffer = (uint8_t *)pvPortCalloc(2 * reg_num, sizeof(uint8_t));
    if (temp_read_buffer == NULL)
        status = eBQ7692_ERR_MALLOC;

    HAL_StatusTypeDef res = HAL_I2C_Mem_Read(&hi2c2, BQ7692_DEV_ADDR, regaddr, I2C_MEMADD_SIZE_8BIT, temp_read_buffer, 2 * reg_num, 100);
    if (res != HAL_OK)
        status = eBQ7692_ERR_I2C;
    for (uint8_t i = 0; i < reg_num; i++)
    {
        uint8_t data = temp_read_buffer[2 * i];
        uint8_t recv_crc = temp_read_buffer[2 * i + 1];
        uint8_t calc_crc = 0;
        if (i == 0)
        {
            uint8_t temp_crc_buffer[2] = {
                BQ7692_DEV_ADDR_R, 
                data,
            };
            calc_crc = crc8(temp_crc_buffer, 2);
        }
        else 
        {
            calc_crc = crc8(&data, 1);
        }

        if (calc_crc != recv_crc)
        {
            status = eBQ7692_ERR_CRC;
            break;
        }
        buffer[i] = data;
    }
    
    vPortFree(temp_read_buffer);
    return status;
}
 