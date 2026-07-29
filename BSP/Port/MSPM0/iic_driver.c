#include "iic_driver.h"
#include "ti_msp_dl_config.h"

#define I2C_TIMEOUT_COUNT 100000U

static int I2C_WaitUntilIdle(I2C_Regs *i2c)
{
    uint32_t timeout = I2C_TIMEOUT_COUNT;
    while (!(DL_I2C_getControllerStatus(i2c) & DL_I2C_CONTROLLER_STATUS_IDLE)) {
        if (--timeout == 0) {
            return -1;
        }
    }
    return 0;
}

static int I2C_WaitWhileBusy(I2C_Regs *i2c)
{
    uint32_t timeout = I2C_TIMEOUT_COUNT;
    while (DL_I2C_getControllerStatus(i2c) & DL_I2C_CONTROLLER_STATUS_BUSY_BUS) {
        if (--timeout == 0) {
            return -1;
        }
    }
    return 0;
}

/**
 * @brief IIC写一个字节数据
 * 
 * @param i2c                   iic句柄
 * @param I2C_TARGET_ADDRESS    目标设备地址
 * @param addr                  寄存器地址
 * @param data                  数据
 * @return int 
 */
int I2C_WriteByte(I2C_Regs *i2c,uint32_t I2C_TARGET_ADDRESS,uint8_t addr,uint8_t data)
{
  uint8_t buff[2] = {0};
  buff[0] = addr;
  buff[1] = data;
  /* Wait for I2C to be Idle */
  if (I2C_WaitUntilIdle(i2c) != 0) {
      return -1;
  }

    /* Send the packet to the controller.
    * This function will send Start + Stop automatically.
    */
		DL_I2C_fillControllerTXFIFO(i2c, &buff[0], 2);
	
    DL_I2C_startControllerTransfer(i2c, I2C_TARGET_ADDRESS,DL_I2C_CONTROLLER_DIRECTION_TX, 2);

      /* Poll until the Controller writes all bytes */
      if (I2C_WaitWhileBusy(i2c) != 0) {
          return -1;
      }

      /* Trap if there was an error */
      if (DL_I2C_getControllerStatus(i2c) &DL_I2C_CONTROLLER_STATUS_ERROR) 
      {
          return -1;
      }
    return 0;
}
/**
 * @brief IIC写多个字节数据
 * 
 * @param i2c                   iic句柄
 * @param I2C_TARGET_ADDRESS    目标设备地址
 * @param data                  数据
 * @param length								数据长度
 * @return int 
 */
int I2C_WriteMultiBytes(I2C_Regs *i2c, uint32_t I2C_TARGET_ADDRESS, uint8_t *data, uint8_t length)
{
    // 参数检查
    if (!data || !length) {
        return -1;
    }
    
    /* 等待I2C空闲 */
    if (I2C_WaitUntilIdle(i2c) != 0) {
        return -1;
    }
    
    /* 填充TX FIFO */
    DL_I2C_fillControllerTXFIFO(i2c, data, length);
    
    /* 启动传输 - 自动发送Start + Stop */
    DL_I2C_startControllerTransfer(i2c, I2C_TARGET_ADDRESS, DL_I2C_CONTROLLER_DIRECTION_TX, length);
    
    /* 等待传输完成 */
    if (I2C_WaitWhileBusy(i2c) != 0) {
        return -1;
    }
    
    /* 检查错误 */
    if (DL_I2C_getControllerStatus(i2c) & DL_I2C_CONTROLLER_STATUS_ERROR) {
        /* 有错误发生 */
        return -1;
    }
    
    return 0; // 成功
}
/**
 * @brief IIC数据读取
 * 
 * @param i2c        IIC句柄
 * @param slave_addr 设备地址
 * @param reg_addr   寄存器地址
 * @param length     读取长度
 * @param data       数据存储地址
 * @return int 
 */
int IIC_Read(I2C_Regs *i2c,unsigned char slave_addr,unsigned char reg_addr,unsigned char length,unsigned char *data)
{
    unsigned i = 0; //记录已读字节数索引
    if (!length) return 0;
    if (!data) return -1;

    if(reg_addr != 0x00)
    {
        DL_I2C_transmitControllerData(i2c, reg_addr);
        i2c->MASTER.MCTR = I2C_MCTR_RD_ON_TXEMPTY_ENABLE;
    }

    DL_I2C_clearInterruptStatus(i2c, DL_I2C_INTERRUPT_CONTROLLER_RX_DONE);
    if (I2C_WaitUntilIdle(i2c) != 0) {
        i2c->MASTER.MCTR = 0;
        return -1;
    }

    DL_I2C_startControllerTransfer(i2c, slave_addr, DL_I2C_CONTROLLER_DIRECTION_RX, length);

    uint32_t timeout = I2C_TIMEOUT_COUNT;
    while(!DL_I2C_getRawInterruptStatus(i2c, DL_I2C_INTERRUPT_CONTROLLER_RX_DONE))
    {
        if(!DL_I2C_isControllerRXFIFOEmpty(i2c))
        {
            uint8_t c;
            c = DL_I2C_receiveControllerData(i2c);
            if (i < length)
            {
                data[i] = c;
                ++i;
            }
        }

        if (--timeout == 0) {
            i2c->MASTER.MCTR = 0;
            DL_I2C_flushControllerTXFIFO(i2c);
            return -1;
        }
    }

    if (!DL_I2C_isControllerRXFIFOEmpty(i2c))
    {
        uint8_t c;
        c = DL_I2C_receiveControllerData(i2c);
        if (i < length)
        {
            data[i] = c;
            ++i;
        }
    }

    i2c->MASTER.MCTR = 0;
    DL_I2C_flushControllerTXFIFO(i2c);

    return (i == length) ? 0 : -1;
}
/**
 * @brief BNO080专用IIC数据读取函数
 * 
 * @param i2c        IIC句柄
 * @param slave_addr 设备地址
 * @param length     读取长度
 * @param data       数据存储地址
 * @return int       0:成功, -1:失败
 */
int BNO080_IIC_Read(I2C_Regs *i2c, unsigned char slave_addr, unsigned char length, unsigned char *data)
{
    unsigned i = 0; // 记录已读字节数索引
    if (!length) return 0;
    if (!data) return -1;
    
    DL_I2C_clearInterruptStatus(i2c, DL_I2C_INTERRUPT_CONTROLLER_RX_DONE);
    DL_I2C_startControllerTransfer(i2c, slave_addr, DL_I2C_CONTROLLER_DIRECTION_RX, length);

    uint32_t timeout = I2C_TIMEOUT_COUNT;
    while(!DL_I2C_getRawInterruptStatus(i2c, DL_I2C_INTERRUPT_CONTROLLER_RX_DONE))
    {
        if(!DL_I2C_isControllerRXFIFOEmpty(i2c))
        {
            uint8_t c;
            c = DL_I2C_receiveControllerData(i2c);
            if (i < length)
            {
                data[i] = c;
                ++i;
            }
        }

        if (--timeout == 0) {
            DL_I2C_flushControllerTXFIFO(i2c);
            return -1;
        }
    }
    
    while (!DL_I2C_isControllerRXFIFOEmpty(i2c) && i < length)
    {
        uint8_t c;
        c = DL_I2C_receiveControllerData(i2c);
        data[i] = c;
        ++i;
    }
    
    DL_I2C_flushControllerTXFIFO(i2c);
    
    return (i == length) ? 0 : -1;
}
void ShortToChar(short sData,unsigned char cData[])
{
	cData[0]=sData&0xff;
	cData[1]=sData>>8;
}
short CharToShort(unsigned char cData[])
{
	return ((short)cData[1]<<8)|cData[0];
}
unsigned char chrTemp[30];
unsigned char str[100];
float a[3],w[3],h[3],Angle[3];
// 
