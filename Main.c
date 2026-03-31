/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"

/* USER CODE BEGIN Includes */
#include "pitches.h"
#include "pitchesPRE.h"
#include "math.h"
#include <stdio.h>
/* USER CODE END Includes */

#define TIM_FREQ 84000000
#define ARR 100

DAC_HandleTypeDef hdac;
TIM_HandleTypeDef htim1;
UART_HandleTypeDef huart2;

uint8_t rxData;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_DAC_Init(void);

void playJurassic(void);
void playNoteDAC(float freq, int duration_ms);

#define PI_F 3.14159265f
#define DAC_OFFSET 200
#define DAC_TOP 3895

void printMenu(void){
    char menu[] = "\r\n--- MENU DE AUDIO ---\r\n"
                  "1. Reproducir Tetris (PWM)\r\n"
                  "2. Reproducir ringtone Jurassic\r\n"
                  "Ingrese una opcion: ";
    HAL_UART_Transmit(&huart2,(uint8_t*)menu, sizeof(menu)-1, HAL_MAX_DELAY);
}

int presForFrequency(int frequency){
    if (frequency == 0)
        return 0;
    return((TIM_FREQ / (ARR * frequency)) - 1);
}

void noTone(void){
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, 0);
}

void playTone(int *tone, int *duration, int*pause, int size){
    for(int i = 0; i < size; i++){
        int prescaler = presForFrequency(tone[i]);
        int dur = duration[i];
        int pauseBetweenTones = 0;
        if(pause != NULL)
           pauseBetweenTones = pause[i] - duration[i];

        __HAL_TIM_SET_PRESCALER(&htim1, prescaler);
        HAL_Delay(dur);
        noTone();
        HAL_Delay(pauseBetweenTones);
    }
}

void playTonePRE(const int *tone, const int *duration, const int*pause, int size){
    for(int i = 0; i < size; i++){
        int prescaler = presForFrequency(tone[i]);
        int dur = duration[i]*2;
        int pauseBetweenTones = 0;
        if(pause != NULL)
           pauseBetweenTones = pause[i] - duration[i];

        __HAL_TIM_SET_PRESCALER(&htim1, prescaler);
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, ARR / 2);
        HAL_Delay(dur);
        noTone();
        HAL_Delay(pauseBetweenTones);
    }
}

void playNoteDAC(float freq, int duration_ms){
    int period_us = (int)(1000000.0f / freq);
    int half_period = period_us / 2;
    int cycles = (duration_ms * 1000) / period_us;

    for(int i = 0; i < cycles; i++){
        HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, DAC_TOP);
        for(volatile int d = 0; d < half_period * 8; d++);

        HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, DAC_OFFSET);
        for(volatile int d = 0; d < half_period * 8; d++);
    }

    HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 2048);
}

void playSwanLake(void){
    for(int repeat = 0; repeat < 3; repeat++){

        float melody[] = {
            659, 622, 659, 622, 659, 494, 587, 523,
            440, 262, 330, 440, 494, 330, 415, 494
        };

        int duration[] = {
            400, 400, 400, 400, 400, 400, 400, 600,
            600, 400, 400, 600, 600, 400, 400, 800
        };

        int size = sizeof(melody)/sizeof(melody[0]);

        for(int i = 0; i < size; i++){
            playNoteDAC(melody[i], duration[i]);
            HAL_Delay(80);
        }

        HAL_Delay(300);
    }

    HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 2048);
}

void playTetris(void){
    playTonePRE(tetrisMelody, tetrisDuration, tetrisPause, TETRIS_SIZE);
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_TIM1_Init();
    MX_USART2_UART_Init();
    MX_DAC_Init();

    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
    HAL_DAC_Start(&hdac, DAC_CHANNEL_1);

    printMenu();

    while (1)
    {
        if(HAL_UART_Receive(&huart2, &rxData, 1, HAL_MAX_DELAY) == HAL_OK){
            if (rxData == '1'){
                char msg1[] = "\r\nReproduciendo Tetris theme...\r\n";
                HAL_UART_Transmit(&huart2, (uint8_t*)msg1, sizeof(msg1)-1, HAL_MAX_DELAY);
                playTetris();
                printMenu();
            }
            else if (rxData == '2'){
                char msg2[] = "\r\nReproduciendo Swan Lake...\r\n";
                HAL_UART_Transmit(&huart2, (uint8_t*)msg2, sizeof(msg2)-1, HAL_MAX_DELAY);
                playSwanLake();
                printMenu();
                HAL_Delay(1000);
            }
        }
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 16;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
    RCC_OscInitStruct.PLL.PLLQ = 2;
    RCC_OscInitStruct.PLL.PLLR = 2;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK){
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK){
        Error_Handler();
    }
}

static void MX_DAC_Init(void)
{
    DAC_ChannelConfTypeDef sConfig = {0};

    hdac.Instance = DAC;
    if (HAL_DAC_Init(&hdac) != HAL_OK){
        Error_Handler();
    }

    sConfig.DAC_Trigger = DAC_TRIGGER_NONE;
    sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;

    if (HAL_DAC_ConfigChannel(&hdac, &sConfig, DAC_CHANNEL_1) != HAL_OK){
        Error_Handler();
    }
}

static void MX_TIM1_Init(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    TIM_OC_InitTypeDef sConfigOC = {0};
    TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 100-1;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&htim1) != HAL_OK){
        Error_Handler();
    }

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK){
        Error_Handler();
    }

    if (HAL_TIM_PWM_Init(&htim1) != HAL_OK){
        Error_Handler();
    }

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;

    if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK){
        Error_Handler();
    }

    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 50;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;

    if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_4) != HAL_OK){
        Error_Handler();
    }

    sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
    sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
    sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
    sBreakDeadTimeConfig.DeadTime = 0;
    sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
    sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
    sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;

    if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK){
        Error_Handler();
    }

    HAL_TIM_MspPostInit(&htim1);
}

static void MX_USART2_UART_Init(void)
{
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart2) != HAL_OK){
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

    GPIO_InitStruct.Pin = B1_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LD2_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1){}
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line){}
#endif
