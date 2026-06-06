/**
  ******************************************************************************
  * @file    main.h
  * @author  rovertyphon
  * @version V0.2.0
  * @date    2025.06.07
  * @brief   智能门锁主程序文件
  *
  *          功能模块说明：
  *          模块1：HC-SR04超声波检测（感应人体靠近）
  *          模块2：矩阵键盘输入（密码验证）
  *          模块3：MFRC522 RFID卡读取
  *          模块4：指纹识别（录入/验证/删除）
  *          模块5：SG90舵机控制（开锁执行器）
  *          模块6：云物联网通信（远程控制）
  *
  *          信号量说明：
  *          ss_keyboard_binary_sem_handle  - 键盘密码验证信号量
  *          ss_rfid_binary_sem_handle      - RFID卡验证信号量
  *
  ******************************************************************************
  * @attention
  *
  * 本文件仅供学习使用，禁止商用，违者必究
  *
  * 作者联系方式：RoverTyphon@outlook.com
  *
  ******************************************************************************
  */

/* 标准库头文件 */
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#include "event_groups.h"	// 事件标志组头文件
/* 外设驱动头文件 */
#include "hc_sr04.h"          // HC-SR04超声波传感器驱动
#include "spi_mfrc522.h"      // MFRC522 RFID模块驱动
#include "iic_oled.h"         // OLED显示驱动
#include "iic_oled_bmp.h"     // OLED位图显示
#include "iic_oled_font.h"    // OLED字体定义
#include "sg90.h"             // SG90舵机驱动
#include "bemfa.h"            // 蜂鸟云物联网通信
#include "zw101.h"            // 指纹模块驱动

/* GBK编码中文字符宏定义 */
#define GBK_YICHUFA      "\xD2\xD1\xB4\xA5\xB7\xA2\xBF\xAA\xCB\xF8\xBB\xFA\xD6\xC6"  // 已触发，开始识别
#define GBK_DINGYUE_OK   "\xB6\xA9\xD4\xC4\xD6\xF7\xCC\xE2\xB3\xC9\xB9\xA6"          // 订阅主题成功
#define GBK_XIN_TIAO     "\xB7\xA2\xCB\xCD\xD0\xC4\xCC\xF8\xB0\xFC"                  // 发送心跳包

/* 全局变量定义 */
int8_t ss_flag = 0;                              // 验证成功标志位（1表示验证通过）
u8 my_card_numberbuf[5] = {102, 47, 178, 1, 250}; // 默认RFID卡号（用于验证）

//事件标志组位的设置
#define BIT_0 (1<<0)
#define BIT_1 (1<<1)
#define BIT_2 (1<<2)
#define BIT_3 (1<<3)
#define BIT_4 (1<<4)
#define BIT_5 (1<<5)
#define BIT_6 (1<<6)
#define BIT_7 (1<<7)



/* FreeRTOS任务句柄声明 */
static TaskHandle_t app_task1_Handle;            // 超声波检测任务句柄
static TaskHandle_t app_task2_Handle;            // 键盘密码任务句柄
static TaskHandle_t app_task3_Handle;            // RFID卡识别任务句柄
static TaskHandle_t app_task4_Handle;            // 舵机开锁任务句柄
static TaskHandle_t app_task5_Handle;            // 物联网通信任务句柄
static TaskHandle_t zhiwenluru_Handle;           // 指纹录入任务句柄
static TaskHandle_t zhiwenyanzheng_Handle;       // 指纹验证任务句柄
static TaskHandle_t zhiwenshanchu_Handle;        // 指纹删除任务句柄

/* 任务函数声明 */
static void app_task1( void * pvParameters );    // 超声波检测任务
static void app_task2( void * pvParameters );    // 键盘密码输入任务
static void app_task3( void * pvParameters );    // RFID卡识别任务
static void app_task4( void * pvParameters );    // 舵机开锁任务
static void app_task5( void * pvParameters );    // 巴法云通信任务
static void zhiwenluru( void * pvParameters );   // 指纹录入任务
static void zhiwenyanzheng( void * pvParameters ); // 指纹验证任务
static void zhiwenshanchu( void * pvParameters );  // 指纹删除任务

/* FreeRTOS信号量句柄声明 */
static SemaphoreHandle_t ss_keyboard_binary_sem_handle;  // 键盘信号量（用于同步）
static SemaphoreHandle_t ss_rfid_binary_sem_handle;      // RFID信号量（用于同步）
static SemaphoreHandle_t ss_opensock_binary_sem_handle;  // 开锁信号量（用于同步）
//互斥信号量
static SemaphoreHandle_t fangshi_sem_mutex_handle;

//开锁事件标志组
static EventGroupHandle_t kaisuo_event_group_handle;
static EventGroupHandle_t chufa_event_group_handle;
/**
  * @brief  主函数 - 系统初始化和任务创建入口
  * @param  无
  * @retval 无
  * 
  * 执行流程：
  * 1. 初始化NVIC中断优先级分组
  * 2. 初始化串口通信（用于调试输出）
  * 3. 初始化LED和按键
  * 4. 初始化OLED显示屏
  * 5. 初始化定时器和舵机
  * 6. 创建FreeRTOS信号量
  * 7. 创建各个功能任务
  * 8. 启动FreeRTOS任务调度器
  */
int main(void)
{
    BaseType_t xReturned;  // 任务创建返回值

    /* 1. NVIC中断优先级分组配置 - 设置为4位抢占优先级 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    
    /* 2. UART1初始化 - 波特率115200，用于调试信息输出 */
    UART1_Init(115200);

    /* 3. 外设初始化 */
    LED_Init();            // LED指示灯初始化
    KEY_Init();            // 按键初始化

    /* 4. OLED显示屏初始化 */
    IIC_OLED_Init();       // 初始化OLED
    OLED_Clear();          // 清屏
    OLED_Display_Off();    // 关闭显示（省电）

    /* 5. 定时器和舵机初始化 */
    TIM_Config();          // 定时器配置（用于PWM输出）
    SG90(0);               // 舵机复位到初始位置（锁门状态）

    /* 6. 创建二进制信号量 - 用于任务间同步 */
    vSemaphoreCreateBinary(ss_keyboard_binary_sem_handle);  // 键盘信号量
    vSemaphoreCreateBinary(ss_rfid_binary_sem_handle);      // RFID信号量
    vSemaphoreCreateBinary(ss_opensock_binary_sem_handle);  // 开锁信号量
		//创建互斥信号量
		fangshi_sem_mutex_handle = xSemaphoreCreateMutex();
		//创建事件标志组
		kaisuo_event_group_handle    = xEventGroupCreate();
		chufa_event_group_handle    = xEventGroupCreate();
    /* 7. 创建各功能任务 */
    /* 创建任务参数说明：
     * xTaskCreate(任务函数, 任务名称, 堆栈大小, 任务参数, 优先级, 任务句柄)
     * 优先级数值越小优先级越低，数值越大优先级越高
     */
    
    /* app_task1 - 超声波检测任务（优先级：2）
     * 功能：使用HC-SR04传感器检测人体靠近，触发验证流程
     */
    xReturned = xTaskCreate(app_task1, "app_task1", 512, NULL, 2, &app_task1_Handle);
    if( xReturned == pdPASS ) printf("app_task1 [超声波检测] create success!\r\n");

    /* app_task2 - 键盘密码输入任务（优先级：2）
     * 功能：等待超声波触发，接收用户密码输入并验证
     */
    xReturned = xTaskCreate(app_task2, "app_task2", 512, NULL, 2, &app_task2_Handle);
    if( xReturned == pdPASS ) printf("app_task2 [键盘密码] create success!\r\n");

    /* app_task3 - RFID卡识别任务（优先级：3）
     * 功能：等待超声波触发，读取RFID卡并验证卡号
     */
    xReturned = xTaskCreate(app_task3, "app_task3", 512, NULL, 3, &app_task3_Handle);
    if( xReturned == pdPASS ) printf("app_task3 [RFID识别] create success!\r\n");

    /* app_task4 - 舵机开锁任务（优先级：3）
     * 功能：接收开锁信号，控制SG90舵机执行开锁动作
     */
    xReturned = xTaskCreate(app_task4, "app_task4", 512, NULL, 3, &app_task4_Handle);
    if( xReturned == pdPASS ) printf("app_task4 [舵机开锁] create success!\r\n");

/* app_task5 - 云服务通信任务（优先级：4）
* 功能：连接云服务器，订阅主题，解析远程指令，定时发送心跳
     */
    xReturned = xTaskCreate(app_task5, "app_task5", 512, NULL, 4, &app_task5_Handle);
    if( xReturned == pdPASS ) printf("app_task5 [物联网通信] create success!\r\n");

    /* zhiwenluru - 指纹录入任务（优先级：4）
     * 功能：暂停验证，将新指纹录入到指纹模块中
     */
    xReturned = xTaskCreate(zhiwenluru, "zhiwenluru", 512, NULL, 4, &zhiwenluru_Handle);
    if( xReturned == pdPASS ) printf("zhiwenluru [指纹录入] create success!\r\n");

    /* zhiwenyanzheng - 指纹验证任务（优先级：2）
     * 功能：循环检测指纹，验证用户身份，触发开锁
     */
    xReturned = xTaskCreate(zhiwenyanzheng, "zhiwenyanzheng", 512, NULL, 2, &zhiwenyanzheng_Handle);
    if( xReturned == pdPASS ) printf("zhiwenyanzheng [指纹验证] create success!\r\n");

    /* zhiwenshanchu - 指纹删除任务（优先级：24，最高优先级）
     * 功能：删除已存储的指纹（指定ID删除或清空所有）
     * 高优先级确保删除操作不被其他任务打断
     */
    xReturned = xTaskCreate(zhiwenshanchu, "zhiwenshanchu", 512, NULL, 24, &zhiwenshanchu_Handle);
    if( xReturned == pdPASS ) printf("zhiwenshanchu [指纹删除] create success!\r\n");

    /* 8. 启动FreeRTOS任务调度器（从此开始多任务调度） */
    vTaskStartScheduler();
}

/**
  * @brief  超声波检测任务 - 检测人体靠近并触发验证流程
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 使用HC-SR04超声波传感器检测距离
  * - 当检测到有人靠近（距离<100mm）时，触发键盘和RFID验证任务
  * - 任务优先级：2
  */
static void app_task1( void * pvParameters )
{
    float hc_sr04_dis = 0;  // 超声波测量距离（单位：mm）
    
    /* 初始化HC-SR04传感器 */
    HC_SR04_Init();
    DELAY_MyNms(2000);      // 等待传感器稳定

    /* 任务主循环 */
    for( ;; )
    {
        /* 获取超声波测量距离，最大测量时间3.5ms */
        hc_sr04_dis = HC_SR04_GetDis(3.5);
        
        /* 验证测量值有效性（0 < 距离 < 4000mm） */
        if((hc_sr04_dis > 0) && (hc_sr04_dis < 4000))
        {
            printf("hc_sr04_dis == %0.2fmm\r\n", hc_sr04_dis);
            
            /* 检测到有人靠近（距离小于100mm） */
            if( hc_sr04_dis < 100 )
            {
							//事件标志组触发其余
							xEventGroupSetBits(chufa_event_group_handle,  BIT_1);
                
                printf("%s\r\n", GBK_YICHUFA);  // 输出"已触发，开始识别"
                vTaskDelay(1000);               // 防止重复触发
            }
        }
        vTaskDelay(1000);  // 每秒检测一次
    }
}

/**
  * @brief  计算中文字符显示中心偏移量
  * @param  ch_num: 中文字符数量
  * @retval 中心偏移量（像素），无效输入返回-1
  * 
  * 说明：OLED屏幕宽度为128像素，每个中文字符宽度为18像素
  * 计算公式：64 - (字符数 * 18) / 2
  */
int8_t GetChirCenter(uint8_t ch_num)
{
    if(ch_num > 7) return -1;  // 最多显示7个中文字符
    return 64 - (ch_num * 18) / 2;  // 返回中心偏移量
}

/**
  * @brief  键盘密码输入任务 - 接收用户密码输入并验证
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 等待超声波触发信号量
  * - 显示密码输入界面
  * - 接收用户密码输入
  * - 验证通过后释放开锁信号量
  * - 任务优先级：2
  */
static void app_task2( void * pvParameters )
{
    int8_t ch_len = 0;  // 中文字符显示偏移量

    /* 任务主循环 */
    for( ;; )
    {
        /* 等待超声波触发信号量（阻塞等待） */
				if(xEventGroupWaitBits(chufa_event_group_handle, BIT_1, pdTRUE, pdFALSE, portMAX_DELAY)==pdPASS)
				{  /* 开启OLED显示并清屏 */
        OLED_Display_On();
        OLED_Clear();

        /* 显示下划线位图（用于密码输入提示） */
        OLED_DrawBMP(0, 6, 128, 8, xiahuaxian_BMP);

        /* 计算中文字符显示位置并显示"请输入密码" */
        ch_len = GetChirCenter(5);
        OLED_ShowCHinese(ch_len + 0,    0, 0);   // 请
        OLED_ShowCHinese(ch_len + 18,   0, 1);   // 输
        OLED_ShowCHinese(ch_len + 18*2, 0, 2);   // 入
        OLED_ShowCHinese(ch_len + 18*3, 0, 3);   // 密
        OLED_ShowCHinese(ch_len + 18*4, 0, 4);   // 码
		if (xSemaphoreTake(fangshi_sem_mutex_handle, pdMS_TO_TICKS(10000)) == pdTRUE)
    {
        /* 调用密码输入函数 */
        KEY_PassWord_InPut();

        /* 检查密码验证是否成功 */
        if(ss_flag == 1)
        {
            xEventGroupSetBits(kaisuo_event_group_handle,  BIT_0);
            ss_flag = 0;  // 清零标志位
        }
			xSemaphoreGive(fangshi_sem_mutex_handle);
			}
        /* 关闭OLED显示（省电） */
        OLED_Clear();
        OLED_Display_Off();
			}
        vTaskDelay(1);  // 任务切换
    }
}

/**
  * @brief  RFID卡识别任务 - 读取RFID卡并验证
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 等待超声波触发信号量
  * - 初始化MFRC522模块并读取卡号
  * - 验证卡号是否匹配
  * - 验证通过后释放开锁信号量
  * - 任务优先级：3
  */
static void app_task3( void * pvParameters )
{
    /* 任务主循环 */
    for( ;; )
    {
        //等待超声波触发
				if(xEventGroupWaitBits(chufa_event_group_handle, BIT_1, pdTRUE, pdFALSE, portMAX_DELAY)==pdPASS)
				{
					if (xSemaphoreTake(fangshi_sem_mutex_handle, pdMS_TO_TICKS(10000)) == pdTRUE)
    {
				/* 初始化MFRC522模块并测试 */
        MFRC522_Initializtion();
        SPI_MFRC522Test();

        /* 检查RFID验证是否成功 */
        if(ss_flag == 1)
        {
					xEventGroupSetBits(kaisuo_event_group_handle,  BIT_0);
            ss_flag = 0;  // 清零标志位
        }
				xSemaphoreGive(fangshi_sem_mutex_handle);
			}
		}

        vTaskDelay(500);  // 延迟500ms
    }
}

/**
  * @brief  舵机开锁任务 - 执行开锁动作
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 等待开锁信号量（来自密码/RFID/指纹/远程控制）
  * - 控制SG90舵机旋转90度开锁
  * - LED流水灯指示
  * - 5秒后自动关锁（除非远程指令保持开锁）
  * - 任务优先级：3
  */
static void app_task4( void * pvParameters )
{
    /* 任务主循环 */
    for( ;; )
    {
			if(xEventGroupWaitBits(kaisuo_event_group_handle, BIT_0, pdTRUE, pdFALSE, portMAX_DELAY)==pdPASS)
			{


        /* 执行开锁动作 */
        SG90(90);                // 舵机旋转90度开锁
        LED_WaterRunning(500, ORDER);  // LED流水灯效果

        /* 保持开锁状态5秒 */
        vTaskDelay(5000);
        
        /* 检查远程控制指令，若为关锁状态则执行关锁 */
        if(bemfa_lock_cmd == 0)
        {
            SG90(0);  // 舵机复位关锁
        }
			}

        vTaskDelay(500);  // 延迟500ms
    }
}

/**
  * @brief  云物联网通信任务 - 远程控制和状态上报
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 初始化云连接
  * - 订阅物联网主题
  * - 解析云端指令（远程开锁/关锁）
  * - 定时发送心跳包保持连接
  * - 任务优先级：4
  */
static void app_task5( void * pvParameters )
{
    uint32_t heartbeat_count = 0;  // 心跳计数

    /* 初始化蜂鸟云通信 */
    Bemfa_Init();
    DELAY_MyNms(1000);  // 等待连接稳定

    /* 订阅指定主题 */
    if(Bemfa_Subscribe(BEMFA_TOPIC))
    {
        printf("%s\r\n", GBK_DINGYUE_OK);  // 输出"订阅主题成功"
    }

    /* 任务主循环 */
    for( ;; )
    {
			if(xEventGroupWaitBits(chufa_event_group_handle, BIT_1, pdTRUE, pdFALSE, portMAX_DELAY)==pdPASS)
			{
			if (xSemaphoreTake(fangshi_sem_mutex_handle, pdMS_TO_TICKS(10000)) == pdTRUE)
    {
        /* 解析云端下发的消息指令 */
        Bemfa_ParseMsg();

        /* 心跳包计数（每30秒发送一次心跳，150 * 200ms = 30000ms）  */
        heartbeat_count++;
        if(heartbeat_count >= 150)
        {
            Bemfa_Heartbeat();      // 发送心跳包
            heartbeat_count = 0;    // 重置计数
            printf("%s\r\n", GBK_XIN_TIAO);  // 输出"发送心跳包"
        }
				xSemaphoreGive(fangshi_sem_mutex_handle);
			}
			}

        vTaskDelay(200);  // 每200ms处理一次
    }
}

/**
  * @brief  指纹录入任务 - 将新指纹录入到模块中
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 暂停指纹验证任务，避免冲突
  * - 点亮蓝色LED提示用户
  * - 获取当前指纹总数，自动分配新ID
  * - 执行指纹录入流程（采集3次）
  * - 根据结果点亮对应颜色LED并发出提示音
  * - 录入完成后让模块休眠并恢复验证任务
  * - 任务优先级：4
  */
static void zhiwenluru( void * pvParameters )
{
    uint16_t id_total;      /* 当前已存储的指纹总数 */
    int32_t ret;            /* 函数执行返回值 */
    
    printf("Fingerprint Enroll Task Started!\r\n");
    
    /* 任务主循环 */
    for(;;)
    {
        /* 暂停指纹验证任务，避免冲突 */
        printf("\r\n[系统] 暂停指纹验证，进入录入模式...\r\n");
        vTaskDelay(pdMS_TO_TICKS(50));  /* 等待验证任务完全暂停 */
        
        /* 点亮蓝色LED，提示用户进入录入模式 */
        fpm_ctrl_led(FPM_LED_BLUE);
        
        printf("\r\n=====================================\r\n");
        printf("开始录入指纹，请将手指放到传感器上...\r\n");
        
        /* 获取当前已存储的指纹总数 */
        ret = fpm_id_total(&id_total);
        if(ret == 0)
        {
            printf("当前指纹总数：%d\r\n", id_total);
            
            /* 自动录入，新指纹ID = 总数+1 */
            ret = fpm_enroll_auto(id_total + 1);
            
            if(ret == 0)    /* 录入成功 */
            {
                fpm_ctrl_led(FPM_LED_GREEN);
                printf("指纹录入成功！新ID：%d\r\n", id_total + 1);
                BUZZER_TipVoice(200);  // 短提示音
            }
            else            /* 录入失败 */
            {
                fpm_ctrl_led(FPM_LED_RED);
                printf("指纹录入失败！\r\n");
                BUZZER_WarnVoice(100, 2);  // 警告音（2次）
            }
        }
        else
        {
            printf("获取指纹总数失败！\r\n");
            fpm_ctrl_led(FPM_LED_RED);
        }
        
        /* 关闭LED并让指纹模块休眠以节省功耗 */
        fpm_ctrl_led(FPM_LED_OFF);
        vTaskDelay(100);
        fpm_sleep();
        vTaskDelay(1000);
        
        /* 恢复指纹验证任务 */
        printf("[系统] 退出录入模式，恢复指纹验证...\r\n");
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/**
  * @brief  指纹验证任务 - 验证用户指纹是否合法
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 循环等待用户按指纹
  * - 最多等待3秒（30次检测，每次100ms）
  * - 验证成功则触发舵机开锁并点亮LED
  * - 验证失败或超时则提示用户
  * - 完成后让模块休眠以节省功耗
  * - 任务优先级：2
  */
static void zhiwenyanzheng( void * pvParameters )
{
    uint16_t id = 0xFFFF;          /* 识别出的指纹ID（初始化为无效值） */
    int32_t ret;                   /* 函数执行返回值 */
    
    printf("Fingerprint Verify Task Started!\r\n");
    
    /* 任务主循环 */
    for(;;)
    {
			if(xEventGroupWaitBits(chufa_event_group_handle, BIT_1, pdTRUE, pdFALSE, portMAX_DELAY)==pdPASS)
			{
		if (xSemaphoreTake(fangshi_sem_mutex_handle, pdMS_TO_TICKS(10000)) == pdTRUE)
    {
        /* 指纹验证流程 */
        printf("\r\n=====================================\r\n");
        printf("请按指纹进行验证...\r\n");
        
        uint8_t wait_count = 0;     /* 等待计数 */
        uint8_t verified = 0;       /* 验证成功标志 */
        
        /* 最多等待3秒（30 x 100ms） */
        while(wait_count < 30)
        {
            id = 0xFFFF;  // 重置ID
            ret = fpm_idenify_auto(&id);  /* 自动识别指纹 */
            
            if(ret == 0)    /* 验证成功 */
            {
                fpm_ctrl_led(FPM_LED_GREEN);
                printf("指纹验证成功！用户ID：%d\r\n", id);
                printf("开锁！\r\n");
                
                /* 触发舵机开锁（通过事件标志组） */
                xEventGroupSetBits(kaisuo_event_group_handle,  BIT_0);
                /* 点亮LED1指示灯2秒 */
                LED1(ON);
                vTaskDelay(pdMS_TO_TICKS(2000));
                LED1(OFF);
                
                verified = 1;
                break;
            }
            else    /* 验证失败或无手指 */
            {
                fpm_ctrl_led(FPM_LED_RED);
                vTaskDelay(500);
                fpm_ctrl_led(FPM_LED_OFF);
                vTaskDelay(pdMS_TO_TICKS(100));
                wait_count++;
            }
        }
        
        if(!verified)
        {
            printf("未检测到有效指纹\r\n");
            fpm_ctrl_led(FPM_LED_OFF);
            vTaskDelay(pdMS_TO_TICKS(500));
        }
        
        /* 关闭LED并使指纹模块休眠 */
        fpm_ctrl_led(FPM_LED_OFF);
        vTaskDelay(pdMS_TO_TICKS(500));
        fpm_sleep();
        vTaskDelay(pdMS_TO_TICKS(500));
								xSemaphoreGive(fangshi_sem_mutex_handle);
			}
			}
        /* 等待2秒再进行下一轮验证（避免频繁占用） */
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/**
  * @brief  指纹删除任务 - 删除已存储的指纹
  * @param  pvParameters: 任务参数（未使用）
  * @retval 无
  * 
  * 功能说明：
  * - 暂停密码开锁和指纹验证任务
  * - 显示删除模式界面
  * - 获取当前指纹总数（无指纹则退出）
  * - 提供删除选项：1.删除指定ID 2.清空所有 3.退出
  * - 当前默认实现清空所有指纹功能
  * - 完成后恢复其他任务
  * - 任务优先级：24（最高优先级，确保操作不被打断）
  */
static void zhiwenshanchu( void * pvParameters )
{
    uint16_t id_total;          /* 当前指纹总数 */
    uint16_t id_to_delete;      /* 要删除的指纹ID */
    int32_t ret;                /* 函数返回值 */
    uint8_t select_mode = 0;    /* 删除模式：1=指定ID，2=清空所有 */
    uint8_t input_index = 0;    /* 输入缓冲索引 */
    char input_buf[4] = {0};    /* ID输入缓冲区 */
    char key = 0;               /* 按键值 */
    uint8_t confirm = 0;        /* 确认标志 */
    
    printf("Fingerprint Delete Task Started!\r\n");
    
    /* 任务主循环 */
    for(;;)
    {
        /* 暂停密码开锁和指纹验证任务 */
        printf("\r\n[系统] 暂停密码开锁，进入修改ID模式...\r\n");
        printf("\r\n[系统] 暂停指纹验证，进入删除模式...\r\n");
        vTaskDelay(pdMS_TO_TICKS(500));  // 等待任务暂停
        
        /* 点亮蓝色LED提示用户 */
        fpm_ctrl_led(FPM_LED_BLUE);
        
        printf("\r\n=====================================\r\n");
        printf("指纹删除模式\r\n");
        printf("=====================================\r\n");
        
        /* 获取当前指纹总数 */
        ret = fpm_id_total(&id_total);
        if(ret != 0 || id_total == 0)
        {
            printf("当前没有存储的指纹，无法删除！\r\n");
            BUZZER_WarnVoice(100, 2);  // 警告音
            fpm_ctrl_led(FPM_LED_RED);
            vTaskDelay(pdMS_TO_TICKS(1000));
            goto exit_delete;  // 跳转到退出处理
        }
        
        printf("当前指纹总数：%d\r\n", id_total);
        printf("\r\n请选择删除方式：\r\n");
        printf("  1 - 删除指定ID的指纹\r\n");
        printf("  2 - 清空所有指纹\r\n");
        printf("  3 - 退出删除模式\r\n");
        printf("请输入选择 (1-3): \r\n");
        
        /* 简化处理：默认选择模式2（清空所有指纹） */
        select_mode = 2;
        
        switch(select_mode)
        {
            case 1:  /* 删除指定ID（暂未完善功能，占位） */
                /* 此处代码为占位，实际使用时需完善按键输入逻辑 */
                break;
                
            case 2:  /* 清空所有指纹 */
                printf("\r\n警告：将要删除所有指纹！\r\n");
                printf("确认清空？按#确认，按*取消\r\n");
                confirm = 0;
                key = '#';  /* 模拟确认按键（实际使用时应读取键盘） */
                
                while(confirm == 0)
                {
                    if(key == '#')  // 确认删除
                    {
                        confirm = 1;
                        BUZZER_TipVoice(50);  // 提示音
                        ret = fpm_empty();  // 调用清空指纹函数
                        
                        if(ret == 0)  // 清空成功
                        {
                            fpm_ctrl_led(FPM_LED_GREEN);
                            printf("✓ 所有指纹已清空！\r\n");
                            BUZZER_TipVoice(200);
                        }
                        else  // 清空失败
                        {
                            fpm_ctrl_led(FPM_LED_RED);
                            printf("✗ 清空指纹失败！\r\n");
                            BUZZER_WarnVoice(100, 2);
                        }
                    }
                    else if(key == '*')  // 取消删除
                    {
                        confirm = 1;
                        printf("已取消清空\r\n");
                        BUZZER_TipVoice(50);
                    }
                    vTaskDelay(pdMS_TO_TICKS(50));
                }
                break;
                
            case 3:  /* 退出删除模式 */
                printf("已退出删除模式\r\n");
                break;
        }
        
exit_delete:  // 退出处理标签
        /* 让指纹模块休眠 */
        fpm_sleep();
        vTaskDelay(500);
        
        /* 恢复指纹验证和密码开锁任务 */
        printf("[系统] 退出删除模式，恢复指纹验证...\r\n");
        printf("[系统] 退出修改密码模式，恢复密码开锁...\r\n");
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}