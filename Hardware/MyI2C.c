#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "MyI2C.h"
#include "AT24C02.h"


//#define SCL_PORT   GPIOB
//#define SCL_PIN    GPIO_Pin_10
void MyI2C_W_SCL(uint8_t BitValue)//SCL进行位写操作
{
	GPIO_WriteBit(GPIOB,GPIO_Pin_10,(BitAction)BitValue);//P10=BitValue;51单片机的SCL是P10
	Delay_us(10);//芯片主频较快要加延时,这里用ms陀螺仪会检测很慢
}

void MyI2C_W_SDA(uint8_t BitValue)//BitValue传入数据非0即1，传入0x80相当于传入1，传入0x00相当于传入0
{
	GPIO_WriteBit(GPIOB,GPIO_Pin_11,(BitAction)BitValue);
	Delay_us(10);//
}

uint8_t MyI2C_R_SCL(void)//SCL读位
{
	uint8_t BitValue;
	BitValue=GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_10);
	Delay_us(10);
	return BitValue;
}

uint8_t MyI2C_R_SDA(void)
{
	uint8_t BitValue;
	BitValue=GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_11);
	Delay_us(10);
	return BitValue;
}

void MyI2C_Initn(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_10|GPIO_Pin_11;//SCL和SDA所在端口
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	
	GPIO_Init(GPIOB,&GPIO_InitStructure);
}

void MyI2C_Start(void)//起始条件
{
	 MyI2C_W_SCL(1);
	 MyI2C_W_SDA(1);
	 MyI2C_W_SDA(0);
	 MyI2C_W_SCL(0);
}

void MyI2C_Stop(void)//起始条件
{
// MyI2C_W_SCL(0);接收应答后默认低电平
	 MyI2C_W_SDA(0);//根据时序图要先拉低SDA确保SDA处于低电平后续才能拉高
	 MyI2C_W_SCL(1);
	 MyI2C_W_SDA(1);
}

void MyI2C_SendByte(uint8_t Byte)//参数明确是要发送的字节,一个字节八位
{		
	uint8_t i;
	for(i=0;i<8;i++)
	{
		MyI2C_W_SDA(Byte&(0x80>>i));//0x1000 0000从最高位开始，任何数&0为0
		MyI2C_W_SCL(1);//提取刚才写入的数据
		MyI2C_W_SCL(0);//除了在结束时要高电平，其余单元时间低电平操作方便衔接
	}
}

uint8_t MyI2C_ReceiveByte(void)//接收数据需要返回值
{		
	uint8_t i, Byte=0x00;
	for(i=0;i<8;i++)
	{
	  MyI2C_W_SDA(1);//确保数据已经放上来有得读取
		MyI2C_W_SCL(1);//主机在SCL高电平时读取数据
		if(MyI2C_R_SDA()==1){Byte|=(0x80>>i);}//把刚才读取到的值放在最高位,当主机循环时钟SCL时，从机有义务改变SDA，此时读取到的SDA都是从机控制放入的
		MyI2C_W_SCL(0);//低电平结束此位读
	}
	return Byte;
}

void MyI2C_SendAck(uint8_t AckBit)//发送应答
{		
		MyI2C_W_SDA(AckBit);
		MyI2C_W_SCL(1);//主机把AckBit放在SDA上，从机读取应答
		MyI2C_W_SCL(0);//进入下一个时序单元
}

uint8_t MyI2C_ReceiveAck(void)//接收数据需要返回值
{		
		uint8_t AckBit;
		MyI2C_W_SDA(1);//主机释放SDA，防止从机干扰，不是强制SDA为高电平，I2C是弱上拉  
		MyI2C_W_SCL(1);//主机在SCL高电平时读取应答
		AckBit=MyI2C_R_SDA();//主机读取应答位，0表示从机给了应答，1表示从机没给应答
		MyI2C_W_SCL(0);//低电平进入下一个单元
	  return AckBit;
}

#define I2C_ACK_RECEIVED  0 // 收到ACK
#define I2C_ACK_TIMEOUT   1 // 超时未收到任何响应
#define I2C_NACK_RECEIVED 2 // 收到NACK

uint8_t MyI2C_Wait_Ack(uint16_t timeout)
{
    uint8_t sda_state;

    /* 1. 主机释放SDA线（准备读取从机应答） */
    MyI2C_W_SDA(1); // 设置为高电平（释放）

    /* 2. 产生时钟脉冲（SCL高电平期间从机会拉低SDA） */
    MyI2C_W_SCL(1);

    /* 3. 等待从机响应（同时检测超时） */
    do {
        sda_state = MyI2C_R_SDA();
        if (timeout == 0) break;
        Delay_us(1);
    } while (sda_state && (--timeout > 0));

    /* 4. 结束时钟脉冲 */
    MyI2C_W_SCL(0);

    /* 5. 判断结果 */
    if (timeout == 0) {
        return I2C_ACK_TIMEOUT; // 超时
    }
    return sda_state ? I2C_NACK_RECEIVED : I2C_ACK_RECEIVED;
}

/**
 * 函    数：I2C读取一个字节
 * 参    数：ack 是否发送应答（1-发送ACK，0-发送NACK）
 * 返 回 值：读取到的字节数据
 * 注意事项：此函数需要在SCL低电平时调用
 */
uint8_t MyI2C_Read_Byte(uint8_t ack)
{
    int8_t i;
    uint8_t rxd = 0;

    MyI2C_W_SDA(1); // 主机释放SDA线（准备读取）

    for (i = 7; i >= 0; i--) // 从高位到低位依次读取
    {
        MyI2C_W_SCL(0); // 确保SCL低电平
        Delay_us(10);   // 延时10us

        MyI2C_W_SCL(1); // SCL拉高（从机输出数据稳定）
        Delay_us(10);

        if (MyI2C_R_SDA()) // 读取当前位
        {
            rxd |= (1 << i); // 置位对应bit（原代码有误，应为|=）
        }

        Delay_us(5);
    }

    MyI2C_W_SCL(0); // SCL拉低（结束数据位传输）
    Delay_us(10);

    // 发送应答/非应答
    if (ack) {
        MyI2C_W_SDA(0); // 拉低SDA（发送ACK）
    } else {
        MyI2C_W_SDA(1); // 保持高电平（发送NACK）
    }

    MyI2C_W_SCL(1); // SCL拉高（从机捕获应答）
    Delay_us(5);
    MyI2C_W_SCL(0); // SCL拉低（恢复空闲状态）
    MyI2C_W_SDA(1); // 释放SDA线
    Delay_us(5);

    return rxd;
}
