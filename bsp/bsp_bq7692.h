#ifndef __BSP_BQ7692_H
#define __BSP_BQ7692_H
#include "FreeRTOS.h"
#include "task.h"
#include "i2c.h"


#define BQ7692_DEV_ADDR (0x08 << 1)
#define BQ7692_DEV_ADDR_W (0x08 << 1)
#define BQ7692_DEV_ADDR_R ((0x08 << 1) + 1)

#define BQ7692_SYS_STAT_REG_ADDR 0x00

#define OV_VOLATGE 4.2
#define UV_VOLATGE 3.2

typedef enum
{
    eBQ7692_OK = 0,
    eBQ7692_ERR_NULL_PTR,    // 空指针
    eBQ7692_ERR_MALLOC,      // 内存分配失败
    eBQ7692_ERR_I2C,         // I2C 底层传输失败
    eBQ7692_ERR_CRC,         // CRC校验错误
    eBQ7692_ERR_PARAM,       // 参数非法
} bq6283_status_e;


void bsp_bq7692_normalmode(void);
void bsp_bq7692_shipmode(void);

void bsp_bq7692_loadgain(void);
void bsp_bq7692_loadoffset(void);

void bsp_bq7692_config(void);
void bsp_bq7692_read_cellvoltage(void);


#endif

