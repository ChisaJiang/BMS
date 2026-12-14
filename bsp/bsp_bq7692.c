#include "bsp_bq7692.h"
#include "bsp_bq7692_reg.h"

static RegisterGroup reg_group;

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
 