#include "stm32f10x.h"
#include "Delay.h"
#include "math.h"
#include "oled.h"
#include "key.h"

#include "BH1750.h"
#include "esp8266.h"
#include "LED.h"
#include "IR_Detect.h"

uint8_t buff[512]={0};

uint16_t i=0;                     //i页面标志
uint16_t MQ2_Val;

extern uint8_t dat[4];
uint8_t key1=0,key2=0,key3=0,connect_flag,mode = 0,led_flag,people,duty;
float light_intensity;
uint16_t light_high_threshold = 600,light_low_threshold = 300;

void ShowData(void);            //数据页面
void GetData(void);             //获取数据
void Alarm(void);               //自动控制函数
void Menu_key_set(void);        //按键扫描
void Key_Mune(void);            //按键切换页面操作
void upload_data(void);

void gpio_Init(void);
void 	diver(void);
void get_data(void);
void AutoControl(void);
void ManualControl(void);
void USART3_Init(void);
int main(void)
{ 
		diver();
    while(1)
    {  
			if(timekey[0]>=timekey[1])          //滴答定时器10ms扫描一次按键
        {
            Menu_key_set();                 //获取按键数据
            timekey[0] = 0;                 //滴答定时器计数清零
        }
        if(timedi[0]>=timedi[1])            //1S执行一次
        {
						get_data();                      //获取传感器数据
//						upload_data();
						timedi[0] = 0;
        }
//					if(mode == 0)
						AutoControl();
//					else 
//						ManualControl();
					Alarm();
        Key_Mune();                         //页面显示
        OLED_Update();                      //数据更新
    }
}

void AutoControl(void)
{
		if(led_flag)
		{
			if( mode == 0)
			{  
				uint16_t brightness;

					// 光强 <= 300 → 最亮（低电平：0 = 最亮）
					if(light_intensity <= 50)
					{
							brightness = 0;
					}
					// 50 < 光强 < 阈值 → 亮度从 0 → 100 线性变大（灯变暗）
					else
					{
							brightness = ((light_low_threshold - light_intensity) * 100) / (light_low_threshold-50);
							// 公式反转适配低电平
							brightness = 100 - brightness;
					}

					// 安全限制
					if(brightness > 100) brightness = 100;
					if(brightness < 0)   brightness = 0;

					LED_SetBrightness(brightness);
			}
			else 
				LED_SetBrightness(100-duty);
		}
		else LED_SetBrightness(99);
			
}
void ManualControl(void)
{
}

void 	diver(void)
{
		SystemInit();  
    Delay_Init();               //滴答定时器初始化
    OLED_Init();                //OLED屏初始化
		Key_Init(); 
		OLED_Clear();  
			IR_Detect_Init();
		LED_PWM_Init();
		Init_BH1750();
	 USART3_Init();
//	
//	OLED_ShowChinese(20,20,"联网中");
//	Delay_ms(400);
//	OLED_Update();
//	ESP8266_Config();
//	Delay_ms(500);
////	//连接网络
//	ConnectToHotspot();
////	//连接巴法云
//	connect_flag = ConnectToBaffServer();
//		
//		if(connect_flag == 1)
//	{
//		OLED_ShowString(20,20,"connect OK",OLED_8X16);
//		OLED_Update();
//		// 订阅所有必要的主题，确保能接收所有控制命令
//		sprintf((char*)buff,"cmd=1&uid=%s&topic=%s,%s\r\n",PRODUCTID,"DATA","switch");
//		WifiSendStr((char*)buff);
//		Delay_ms(500);
//		connect_flag = 2;
//	}
//	else
//	{
//		OLED_ShowString(40,28,"ERROR",OLED_8X16);
//	}
	OLED_Clear();
	OLED_Update();
}
void get_data(void)
{
			light_intensity = read_BH1750();
			people = IR_Detect_Get_State();
	
			if(mode == 0)
			{
				if(light_intensity >= light_high_threshold || people == 1)
					led_flag  = 0;
				else if(light_intensity <= light_low_threshold && people == 0)
					led_flag = 1;
			}
				ShowData();
				OLED_Update(); 
			//数据更新
}
void gpio_Init(void)
{
	
}

void Menu_key_set(void)         //按键扫描
{
		key1 = Get_Key_1();             //按键1调节页面
    key2 = Get_Key_2();             //按键2调节时间
    key3 = Get_Key_3();             //按键3调节时间
    

		if(mode == 0)
		{
				if(key1 == 1)   {i++;}          //按键1按下页面更新
				if(i >= 3)      {i = 0;}      //有几个页面 i >= j，j就改为多少 
		}
		else 
		{
				if(key1 == 1)   {i++;}          //按键1按下页面更新
				if(i == 1)      {i = 3;}      //有几个页面 i >= j，j就改为多少 
			else 	if(i>=4) i = 0; 
		}
}


void Key_Mune(void)         //按键页面切换
{
    if(i == 0)          
			{
				OLED_Clear();  ShowData();
					if(key2 == 2)//
						mode = 0;
					if(key3 == 3)
						mode = 1;
			}
  if(i == 1)     
			{
				if(key2 == 2)
				{
					light_high_threshold += 200;
					if(light_high_threshold>=2000)
						light_high_threshold = light_low_threshold;
				}
				if(key3 == 3)
				{
					light_high_threshold-=50;
					if(light_high_threshold <=light_low_threshold || light_high_threshold >2000)
						light_high_threshold = 2000;
				}
				OLED_Clear();  ShowData();
			}
		else 	if(i == 2)     
			{
				if(key2 == 2)
				{
					light_low_threshold += 200;
					if(light_low_threshold>=light_high_threshold)
						light_low_threshold = 0;
				}
				if(key3 == 3)
				{
					light_low_threshold-=50;
					if(light_low_threshold <=0 || light_low_threshold >2000)
						light_low_threshold = light_high_threshold;
				}
				OLED_Clear();  ShowData();
			}
			if(i == 3)     
			{
					if(key2 == 2)
						led_flag = !led_flag;
					if(key3 == 3)
						duty +=10;
					if(duty >100)
						duty = 0;
				OLED_Clear();  ShowData();
			}
}

void Alarm(void)            //数据处理，判断数据是否异常，异常后执行的操作
{

}

void ShowData(void)         //数据页面显示
{
    if(i==0)       
    {
			//ph,water_high,O2,temp,light_intensity,
			if(mode ==0)
			OLED_Printf(0,0,OLED_8X16,"Auto %d",people);
			else
			OLED_Printf(0,0,OLED_8X16,"Manual");
			OLED_Printf(0,32,OLED_8X16,"light:%.2f",light_intensity);//
    }
		if(i==1)       
    {
			OLED_Printf(0,0,OLED_8X16," light_threshold");
			OLED_Printf(0,16,OLED_8X16,"high:%d ", light_high_threshold);//
    }
		if(i==2)       
    {
			OLED_Printf(0,0,OLED_8X16," light_threshold");
			OLED_Printf(0,16,OLED_8X16,"low:%d ", light_low_threshold);//
    }
		if(i==3)       
    {
			if(led_flag )
				OLED_Printf(0,0,OLED_8X16,"LED:open ");//
			else 
				OLED_Printf(0,0,OLED_8X16,"LED:colse ");//
			OLED_Printf(0,16,OLED_8X16,"Duty:%d ",duty);//
    }
}


void upload_data(void)
{
	unsigned char upload_ret = 0;
	// 只有在已授权状态下才上传数据
	if(connect_flag == 2)
	{		
			//向服务器发送数据
			sprintf((char*)buff,
				"cmd=2&uid=%s&topic=%s&msg=#%d#%.2f#%d#%d#%d#\r\n",
			PRODUCTID,"DATA",
											mode,light_intensity,
											light_high_threshold,light_low_threshold,led_flag);
			WifiSendStr((char*)buff);
			memset(buff, 0, 128);
	}
	 if(upload_ret != 0)  // 上传失败=服务器连接断开
    {
        connect_flag = 1;  // 设为非0，告诉主循环连接断了（值可自定义，非0即可）
    }
}

// USART3 初始化  TX=PB10 RX=PB11 波特率9600 开启接收中断
void USART3_Init(void)
{
    // 1. 开时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    // 2. GPIO配置
    GPIO_InitTypeDef GPIO_InitStructure;

    // TX PB10 复用推挽
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // RX PB11 上拉输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 3. 串口参数配置
    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = 9600;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART3, &USART_InitStructure);

    // 4. 中断配置
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // 5. 使能接收中断
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);

    // 6. 使能串口
    USART_Cmd(USART3, ENABLE);
}


// USART3 中断服务函数
void USART3_IRQHandler(void)
{
    uint8_t temp;

    // 接收非空中断
    if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)
    {
        temp = USART_ReceiveData(USART3); // 读取接收到的数据
			switch (temp)
			{
				case 0x01:
				{
					mode =1;
					led_flag = 1;
				}
				break;
				case 0x02:
				{
					mode = 1;
					led_flag = 0;
				}
				break;
				case 0x03:
				{
					mode = 1;
					duty+=10;
					if(duty > 100)
						duty = 0;
				}
				break;
				case 0x04:
				{
					mode = 1 ;
					duty -= 10;
					if(duty<=0)
						duty = 100;
				}
				break;
				case 0x05:
				{
					mode = 0;
				}
				break;
			
			
			}
    }
}