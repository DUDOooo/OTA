#include "stm32f10x.h"                  // Device header
#include <stdio.h>//printf
#include <stdarg.h>//封装sprintf
#include <String.h>
#include "serial.h"  
#include "MyDMA.h"  
#include "stm32f10x_usart.h"

uint8_t U0_RxBuff[U0_RX_SIZE];//创建串口接收缓冲区一维数组，在头文件中定义数组
uint8_t U0_TxBuff[U0_TX_SIZE];
UCB_CB U0CB;

void Usart0_Init(uint32_t bandrate){//波特率做参数，串口常用波特率921600

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);

	
  GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_PP;//复用推挽输出模式
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9;//发送IO口 
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;//接收可上拉可浮空
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate=9600;//波特率，内部会自动算好分频给BRR寄存器
	USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不使用硬件流控，ctrl+alt+空格引出联想参数
	USART_InitStructure.USART_Mode=USART_Mode_Tx|USART_Mode_Rx;
	USART_InitStructure.USART_Parity=USART_Parity_No; //不校验
	USART_InitStructure.USART_StopBits=USART_StopBits_1;//停止位
	USART_InitStructure.USART_WordLength=USART_WordLength_8b;//字长
	USART_Init(USART1,&USART_InitStructure);
	
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启RXNE标志位到NVIC的输出
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//中断分组，2分组就是抢占和子优先级
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel=USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=1;
	NVIC_Init(&NVIC_InitStructure);
	
	U0Rx_PtrInit();
	//MyDMA_Init();
	USART_Cmd(USART1,ENABLE);

} 

void U0Rx_PtrInit(void)
{
	U0CB.URxDataIN=&U0CB.URxDataPtr[0];//1.IN和OUT指针首先都指向0号选手
	U0CB.URxDataOUT=&U0CB.URxDataPtr[0];
	U0CB.URxDataEND=&U0CB.URxDataPtr[NUM-1];
	U0CB.URxDataIN->start=U0_RxBuff;
	U0CB.URxCounter=0;
}


void USART1_IRQHandler(void)//mds中找，在中断函数里面接收数据,接收数据包然后存在RXPACKET里
{
	
	if(USART_GetITStatus(USART1,USART_IT_IDLE)==SET)//产生了空闲中断
	{
		USART_GetFlagStatus(USART1,USART_FLAG_IDLE);//读取START寄存器
		USART_ReceiveData(USART1);//读取串口1的数据寄存器
		U0CB.URxCounter+=(U0_RX_MAX+1)-DMA_GetCurrDataCounter(DMA1_Channel1);//计算DMA累加值，DMA_GetCurrDataCounter表示DMA尚未完成传输的量
		U0CB.URxDataIN->end=&U0_RxBuff[U0CB.URxCounter-1];//指针取址
		U0CB.URxDataIN++;
		if(U0CB.URxDataIN==U0CB.URxDataEND)
		{
			U0CB.URxDataIN=&U0CB.URxDataPtr[0];//防止数组越界
		}
		if(U0_RX_SIZE-U0CB.URxCounter>=U0_RX_MAX)//判断缓冲区剩余空间还能不能满足一组数据存储
		{
			U0CB.URxDataIN->start=&U0_RxBuff[U0CB.URxCounter];
		}
		else
		{
			U0CB.URxDataIN->start=U0_RxBuff;
			U0CB.URxCounter=0;//剩余空间容不下一组完整数组则回到起始位置重新开始
		}
				USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	}
}

void MyMDA_Transfer(void)//二次用DMA转移数据
{
	DMA_Cmd(DMA1_Channel1,DISABLE);//关闭DMA才能重新写值给传输计数器
	DMA_SetCurrDataCounter(DMA1_Channel1,U0_RX_MAX+1); 
	DMA_Cmd(DMA1_Channel1,ENABLE);
	
	while(DMA_GetFlagStatus(DMA1_FLAG_TC1)==RESET);//转运完成标志位,转运需要时间RESET表示还没有完成等待转运结果
	DMA_ClearFlag(DMA1_FLAG_TC1);
}

void Serial_Printf(char *format,...)//...用于接收后面的可变量参数列表,不确定个数和参数类型
{
	uint16_t i;
	va_list listdata;//va_list类型名，无符号指针形式；listdata是变量名
	va_start(listdata,format);//从listdata开始接收参数表，format最后一个固定参数
	vsprintf((char*)U0_TxBuff ,format,listdata);//封装格式用vsprintf,使用参数列表发送格式化输出到字符串,format格式化
	va_end(listdata);//释放参数列表
	
	for(i=0;i<strlen((const char*)U0_TxBuff);i++)
	{
		while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET);//手册中规定USART_FLAG_TXE写入后自动清零
		USART_SendData(USART1,U0_TxBuff[i]);
	}
		while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET);//		确保最后一个字节发完后再退出
}




#if 0
	
uint8_t Serial_RxPacket[100];//注意参数量值
uint8_t Serial_RxFlag;

void Serial_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_PP;//复用推挽输出模式
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;//接收可上拉可浮空
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate=9600;//波特率，内部会自动算好分频给BRR寄存器
	USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不使用流控，ctrl+alt+空格引出联想参数
	USART_InitStructure.USART_Mode=USART_Mode_Tx|USART_Mode_Rx;
	USART_InitStructure.USART_Parity=USART_Parity_No; //不校验
	USART_InitStructure.USART_StopBits=USART_StopBits_1;//停止位
	USART_InitStructure.USART_WordLength=USART_WordLength_8b;//字长
	USART_Init(USART1,&USART_InitStructure);
	
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启RXNE标志位到NVIC的输出
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//分组
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel=USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=1;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(USART1,ENABLE);
}

void Serial_SendByte(uint8_t Byte)
{
	USART_SendData(USART1,Byte);
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET);//手册中规定USART_FLAG_TXE写入后自动清零
}

void Serial_SendArray(uint8_t *Array,uint16_t Lenght)//传递数组需要用指针,*指向首地址
{
	uint16_t i;
	for(i=0;i<Lenght;i++)
	{
		Serial_SendByte(Array[i]);
	}
}

void Serial_SendString(char *String)
{
	uint8_t i;
	for(i=0;String[i]!='\0';i++)
	{
		Serial_SendByte(String[i]);
	}
}

uint32_t Serial_Pow(uint32_t X,uint32_t Y)
{
	uint32_t Result=1;
	while(Y--)
	{
		Result*=X;
	}
	return Result;
}

void Serial_SendNumber(uint32_t Number,uint8_t Lenght)
{
	uint8_t i;
	for(i=0;i<Lenght;i++)
	{
		Serial_SendByte(Number/Serial_Pow(10,Lenght-i-1)%10+'0');
	}
}

int fputc(int ch,FILE*f)//printf函数移植
{
	Serial_SendByte(ch);
	return ch;
}

void Serial_Printf(char *format,...)//...用于接收后面的可变量参数列表
{
	char String[100];//定义输出字符串
	va_list arg;//va_list类型名，arg是变量名
	va_start(arg,format);//从foemat开始接收参数表，放在arg里面
	vsprintf(String ,format,arg);//封装格式用vsprintf
	va_end(arg);//释放参数列表
	Serial_SendString(String);//把string发送出去
}

//uint8_t Serial_GetRxFlag(void)
//{
//	if(Serial_RxFlag==1)
//	{
//		Serial_RxFlag=0;
//		return 1;
//	}
//	return 0;
//}

void USART1_IRQHandler(void)//mds中找，在中断函数里面接收数据,接收数据包然后存在RXPACKET里
{
	static uint8_t RxState=0;//接收前标志一下当前状态
	static uint8_t pRxPacket=0;//指示接收到哪一位数据
	
	if(USART_GetITStatus(USART1,USART_IT_RXNE)==SET)//先判断中断标志位
	{
		uint8_t RxData=USART_ReceiveData(USART1);//获取RxData
		if(RxState==0)//当前状态等待包头
		{
			if(RxData=='@'&&Serial_RxFlag==0)//收到包头
			{
				RxState=1;
				pRxPacket=0;
			}
		}
		else if(RxState==1)//等待接收数据，加else防止两个if同时成立
		{
			if(RxData=='\r')//不确定多少个字符所以每次都要判断是不是末位
			{
				RxState=2;
			}
			else
			{
				Serial_RxPacket[pRxPacket]=RxData;//[1]表示[]里一共有几个数
				pRxPacket++;
			}
			}
		else if(RxState==2)//等待包尾
		{
			if(RxData=='\n')//收到包尾
			{
				RxState=0;
				Serial_RxPacket[pRxPacket]='\0';//字符串最后要'\n'(回车键换行)结束
				Serial_RxFlag=1;
			}
		}
				USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	}
}
#endif
