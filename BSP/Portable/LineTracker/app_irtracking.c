#include "app_irtracking.h"
#include "../ChassisDrive/chassis_drive.h"
#define IRTrack_Trun_KP (150)
#define IRTrack_Trun_KI (0) 
#define IRTrack_Trun_KD (10) 

int pid_output_IRR = 0;
uint8_t trun_flag = 0;

// 调试变量：导出给OLED显示
int g_debug_err = 0;
int g_debug_pid_out = 0;

int g_line_speed = 300;  // 固定巡线基础速度，不受 OpenMV 距离数据影响
float PID_IR_Calc(int8_t actual_value)
{

	float IRTrackTurn = 0;
	int8_t error;
	static int8_t error_last=0;
	static float IRTrack_Integral;

	error=actual_value;
	
	IRTrack_Integral +=error;
	
	//位置式pid    Positional pid
	IRTrackTurn=error*IRTrack_Trun_KP
							+IRTrack_Trun_KI*IRTrack_Integral
							+(error - error_last)*IRTrack_Trun_KD;
    error_last = error;
	return IRTrackTurn;
}

// //I2C写数据    I2C Write Data
// void IRI2C_WriteByte(uint8_t addr, uint8_t dat) {
//     uint8_t temp[2];
//     temp[0] = addr;
//     temp[1] = dat;
 
//     DL_I2C_fillControllerTXFIFO(I2C_1_INST, temp, 2);
//     while (!(DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_IDLE));
 
//     DL_I2C_startControllerTransfer(I2C_1_INST, IR_I2C_ADDR, DL_I2C_CONTROLLER_DIRECTION_TX, 2);
//     while (DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_BUSY_BUS);
//     while (!(DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_IDLE));
//     DL_I2C_flushControllerTXFIFO(I2C_1_INST);
// }

// //I2C读数据    I2C Read Data
// uint8_t IRI2C_ReadByte(uint8_t addr) {
//     uint8_t data;
 
//     DL_I2C_fillControllerTXFIFO(I2C_1_INST, &addr, 1);
	
// 	DL_I2C_disableInterrupt(I2C_1_INST, DL_I2C_INTERRUPT_CONTROLLER_TXFIFO_TRIGGER);
	
//     while (!(DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_IDLE));
//     DL_I2C_startControllerTransfer(I2C_1_INST, IR_I2C_ADDR, DL_I2C_CONTROLLER_DIRECTION_TX, 1);
//     while (DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_BUSY_BUS);
//     while (!(DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_IDLE));
// //    DL_I2C_flushControllerTXFIFO(I2C_1_INST);
 
//     DL_I2C_startControllerTransfer(I2C_1_INST, IR_I2C_ADDR, DL_I2C_CONTROLLER_DIRECTION_RX, 1);
//     while (DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_BUSY_BUS);
//     while (!(DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_IDLE));
//     data = DL_I2C_receiveControllerData(I2C_1_INST);
 
//     return data;
// }

//获取八路灰度循迹巡线模块的数据   Getting data from the 8-way patrol module
// void deal_IRdata(u8 *x1,u8 *x2,u8 *x3,u8 *x4,u8 *x5,u8 *x6,u8 *x7,u8 *x8)
// {
// 	u8 IRbuf = 0xFF;
// 	IRbuf = IRI2C_ReadByte(0x30);
	
// 	*x1 = (IRbuf>>7)&0x01;
// 	*x2 = (IRbuf>>6)&0x01;
// 	*x3 = (IRbuf>>5)&0x01;
// 	*x4 = (IRbuf>>4)&0x01;
// 	*x5 = (IRbuf>>3)&0x01;
// 	*x6 = (IRbuf>>2)&0x01;
// 	*x7 = (IRbuf>>1)&0x01;
// 	*x8 = (IRbuf>>0)&0x01;
// }


// void printf_i2c_data(void)
// {
//     static uint8_t ir_x1,ir_x2,ir_x3,ir_x4,ir_x5,ir_x6,ir_x7,ir_x8;
//     deal_IRdata(&ir_x1,&ir_x2,&ir_x3,&ir_x4,&ir_x5,&ir_x6,&ir_x7,&ir_x8);
//     printf("x1:%d,x2:%d,x3:%d,x4:%d,x5:%d,x6:%d,x7:%d,x8:%d\r\n",ir_x1,ir_x2,ir_x3,ir_x4,ir_x5,ir_x6,ir_x7,ir_x8);
// }

bool LineWalking(uint16_t *sensor_data)
{
    /*
     * 传感器从左到右：x1 ~ x8
     * 0 = 检测到黑线
     * 1 = 白色地面
     * 权值越靠左越负，越靠右越正。
     */
    static const int8_t weight[8] = {
        -10, -8, -5, -1,
          1,  5,  8, 10
    };

    static int8_t last_err = 0;

    int16_t weighted_sum = 0;
    uint8_t black_count = 0;

    for (uint8_t i = 0; i < 8; i++)
    {
        if (sensor_data[i] == 0)  // 当前传感器检测到黑线
        {
            weighted_sum += weight[i];
            black_count++;
        }
    }

    if (black_count == 0)
    {
        /*
         * 1111 1111：全部为白色，说明传感器丢线。
         * 保持上一次转向方向继续寻找黑线。
         */
        if (last_err > 0)
        {
            last_err = 10;
        }
        else if (last_err < 0)
        {
            last_err = -10;
        }
        else
        {
            last_err = 0;
        }
    }
    else if (black_count == 8)
    {
        /*
         * 0000 0000：全部检测到黑色。
         * 可能是十字路口、宽线或起止区域。
         * 默认保持直行。
         */
        last_err = 0;
    }
    else
    {
        /*
         * 对所有检测到黑线的传感器权值求平均。
         * 自动覆盖其余全部组合。
         */
        last_err = (int8_t)(weighted_sum / black_count);
    }

    pid_output_IRR = (int)PID_IR_Calc(last_err);

    // OLED调试信息
    g_debug_err = last_err;
    g_debug_pid_out = pid_output_IRR;

    return ChassisDrive_SetMotion((int16_t)g_line_speed,
                                  (int16_t)pid_output_IRR);
}
