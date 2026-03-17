/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    : main.c
  * @brief   : MAX30100 Heart Rate + SpO2 - STM32F103
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include "max30100.h"

I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
uint16_t red[16], ir[16];
uint8_t samples;
uint16_t bpm = 0;

#define BUFFER_SIZE 400
uint16_t ir_buffer[BUFFER_SIZE];
uint8_t buffer_idx = 0;
uint32_t last_calc_time = 0;
/* USER CODE END PV */

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_I2C1_Init();

  if (MAX30100_Init(&hi2c1) != HAL_OK) {
    while (1) { HAL_Delay(100); }
  }

  while (1)
  {
    if (MAX30100_ReadFIFO(&hi2c1, red, ir, &samples) == HAL_OK && samples > 0)
    {
      for (uint8_t i = 0; i < samples; i++)
      {
        ir_buffer[buffer_idx] = ir[i];
        buffer_idx = (buffer_idx + 1) % BUFFER_SIZE;
      }

      uint32_t now = HAL_GetTick();
      if (now - last_calc_time >= 1000)
      {
        bpm = MAX30100_CalculateBPM(ir_buffer, BUFFER_SIZE, 400);
        last_calc_time = now;
      }

      if (ir[0] > 60000) MAX30100_SetLEDCurrent(&hi2c1, 0x1F, 0x1F);
      else if (ir[0] < 20000) MAX30100_SetLEDCurrent(&hi2c1, 0x3F, 0x3F);
    }

    HAL_Delay(2);  // 500Hz polling
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) Error_Handler();
}

static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK) Error_Handler();
}

static void MX_GPIO_Init(void)
{
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) {}
#endif