/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

//---------------MODE---------------
#define SLEEP_MODE							0
#define STNBY_MODE							1
#define TRANSMIT_MODE						3
#define RXCONTIN_MODE						5
#define RXSINGLE_MODE						6

//--------------BANDWIDTH------------
#define BW_7_8KHZ								0
#define BW_10_4KHz							1
#define BW_15_6Khz							2
#define BW_20_8KHz							3
#define BW_31_25Khz							4
#define BW_41_7KHz							5
#define BW_62_5KHz							6
#define BW_125KHz								7
#define BW_250KHz								8
#define BW_500KHz								9

//-------------CODING RATE-------------
#define CR_4_5 									1
#define CR_4_6									2
#define CR_4_7									3
#define CR_4_8									4

//-----------SPREADING FACTORS----------
#define SF_7										7
#define SF_8										8
#define SF_9										9
#define SF_10										10
#define SF_11										11
#define SF_12										12

//--------------POWER GAIN---------------
#define POWER_11db							0xF6
#define POWER_14db							0xF9
#define POWER_17db							0xFC
#define POWER_20db							0xFF

//---------------REGISTER----------------
#define RegFifo									0x00
#define RegOpMode 							0x01
#define RegFrfMsb 							0x06
#define RegFrfMid 							0x07
#define RegFrfLsb								0x08
#define RegPaConfig							0x09
#define RegOcp									0x0B
#define RegLna									0x0C
#define RegFifoAddrPtr					0x0D
#define	RegFifoTxBaseAddr				0x0E			
#define	RegFifoRxBaseAddr				0x0F

#define	RegFifoRxCurrentAddr		0x10
#define	RegIrqFlags							0x12
#define	RegRxNbBytes						0x13
#define	RegPktRssiValue					0x1A
#define	RegModemConfig1					0x1D
#define	RegModemConfig2					0x1E
#define RegSymbTimeoutLsb				0x1F
#define	RegPreambleMsb					0x20
#define	RegPreambleLsb					0x21
#define	RegPayloadLength				0x22
#define	RegModemConfig3					0x26
#define RegSyncWord							0x39

#define	RegDioMapping1					0x40
#define RegDioMapping2					0x41
#define RegVersion							0x42

//------------LORA STATUS-------------
#define LORA_OK									200
#define LORA_NOT_FOUND					404
#define LORA_LARGE_PAYLOAD			413
#define LORA_UNAVAILABlE				503

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */
typedef struct LoRa_setting{
	
	// Hardware setings:
	GPIO_TypeDef* cs_port;
	uint16_t	cs_pin;
	GPIO_TypeDef*	reset_port;
	uint16_t reset_pin;
	GPIO_TypeDef* DIO0_port;
	uint16_t DIO0_pin;
	SPI_HandleTypeDef* SPIx;
	
	// Module settings:
	int current_mode;
	int frequency;
	uint8_t	spredingFactor;
	uint8_t	bandWidth;
	uint8_t crcRate;
	uint16_t preamble;
	uint8_t	power;
	uint8_t	overCurrentProtection;
	
} LoRa_t;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
	void LoRa_reset(LoRa_t* LoRa);
	uint16_t LoRa_init(LoRa_t* LoRa);
	void LoRa_startReceiving(LoRa_t* LoRa);
	uint8_t LoRa_transmit(LoRa_t* LoRa, uint8_t* data_transmit, uint8_t length, uint16_t timeout);
	uint8_t LoRa_receive(LoRa_t* LoRa, uint8_t* data_receive, uint8_t length);

	void LoRa_reset(LoRa_t* LoRa){
		HAL_GPIO_WritePin(LoRa->reset_port, LoRa->reset_pin, GPIO_PIN_RESET);
		HAL_Delay(1);
		HAL_GPIO_WritePin(LoRa->reset_port, LoRa->reset_pin, GPIO_PIN_SET);
		HAL_Delay(100);
	}
	
	uint8_t LoRa_isvalid(LoRa_t* LoRa){
		return 1;
	}
	
	void LoRa_readReg(LoRa_t* LoRa, uint8_t* address, uint16_t r_length, uint8_t* output, uint16_t w_length){
		HAL_GPIO_WritePin(LoRa->cs_port, LoRa->cs_pin, GPIO_PIN_RESET);
		HAL_SPI_Transmit(LoRa->SPIx, address, r_length, 2000);
		while(HAL_SPI_GetState(LoRa->SPIx) != HAL_SPI_STATE_READY);
		HAL_SPI_Receive(LoRa->SPIx, output, w_length, 2000);
		while(HAL_SPI_GetState(LoRa->SPIx) != HAL_SPI_STATE_READY);
		HAL_GPIO_WritePin(LoRa->cs_port, LoRa->cs_pin, GPIO_PIN_SET);
	}
	
	void LoRa_writeReg(LoRa_t* LoRa, uint8_t* address, uint16_t r_length, uint8_t* values, uint16_t w_length){
		HAL_GPIO_WritePin(LoRa->cs_port, LoRa->cs_pin, GPIO_PIN_RESET);
		HAL_SPI_Transmit(LoRa->SPIx, address, r_length, 2000);
		while(HAL_SPI_GetState(LoRa->SPIx) != HAL_SPI_STATE_READY);
		HAL_SPI_Transmit(LoRa->SPIx, values, w_length, 2000);
		while(HAL_SPI_GetState(LoRa->SPIx) != HAL_SPI_STATE_READY);
		HAL_GPIO_WritePin(LoRa->cs_port, LoRa->cs_pin, GPIO_PIN_SET);
	}
	
	uint8_t LoRa_read(LoRa_t* LoRa, uint8_t address){
		uint8_t read_data;
		uint8_t data_addr;
		
		data_addr = address & 0x7F;
		LoRa_readReg(LoRa, &data_addr, 1, &read_data, 1);
		
		return read_data;
	}
	
	void LoRa_write(LoRa_t* LoRa, uint8_t address, uint8_t value){
		uint8_t write_data;
		uint8_t data_addr;
		
		data_addr = address | 0x80;
		write_data = value;
		LoRa_readReg(LoRa, &data_addr, 1, &write_data, 1);
		
	}
	
	
	void LoRa_gotoMode(LoRa_t* LoRa, int mode){
		uint8_t read;
		uint8_t data;
		
		read = LoRa_read(LoRa, RegOpMode);
		data = read;
		
		if(mode == SLEEP_MODE){
			data = (read & 0xF8) | 0x00;
			LoRa->current_mode = SLEEP_MODE;
		}else if(mode == STNBY_MODE){
			data = (read & 0xF8) | 0x01;
			LoRa->current_mode = STNBY_MODE;
		}else if(mode == TRANSMIT_MODE){
			data = (read & 0xF8) | 0x03;
			LoRa->current_mode = TRANSMIT_MODE;
		}else if(mode == RXCONTIN_MODE){
			data = (read & 0xF8) | 0x05;
			LoRa->current_mode = RXCONTIN_MODE;
		}else if(mode == RXSINGLE_MODE){
			data = (read & 0xF8) | 0x06;
			LoRa->current_mode = RXSINGLE_MODE;
		}
		
		LoRa_write(LoRa, RegOpMode, data);
	}
	
	void LoRa_setFrequency(LoRa_t* LoRa, int fre){
		uint8_t data;
		uint32_t F;
		F = (fre * 524288) >> 5;
		
		//write Msb;
		data = F >> 16;
		LoRa_write(LoRa, RegFrfMsb, data);
		
		//write Mid
		data = F >> 8;
		LoRa_write(LoRa, RegFrfMid, data);
		
		//write Lsb
		data = F >> 0;
		LoRa_write(LoRa, RegFrfLsb, data);
	}
	
	void LoRa_setOCP(LoRa_t* LoRa, uint8_t current){
		uint8_t OcpTrim = 0;
		if(current<45)current = 45;
		if(current>240)current = 250;
		if(current<=120) OcpTrim = (current-45)/5;
		else if(current<=240) OcpTrim = (current+30)/10;
		OcpTrim = OcpTrim + (1<<5);
		LoRa_write(LoRa, RegOcp, OcpTrim);
		HAL_Delay(10);		
	}
	
	void LoRa_setPower(LoRa_t* LoRa, uint8_t power){
		LoRa_write(LoRa, RegPaConfig, power);
		HAL_Delay(10);
	}
	
	void LoRa_setTOMsb_setCRCon(LoRa_t* LoRa){
		uint8_t read, data;
		
		read = LoRa_read(LoRa, RegModemConfig2);
		data = read | 0x07;
		LoRa_write(LoRa, RegModemConfig2, data);
		HAL_Delay(10);
	}
	
	void LoRa_setLowDaraRateOptimization(LoRa_t* LoRa, uint8_t value){
		uint8_t read, data;
		
		read = LoRa_read(LoRa, RegModemConfig3);
		
		if(value)
			data = read | 0x08;
		else
			data = read & 0xF7;
		LoRa_write(LoRa, RegModemConfig3, data);
		HAL_Delay(10);
	}
	
	void LoRa_setAutoLDO(LoRa_t* LoRa){
		double BW[] = {7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125.0, 250.0, 500.0};
		LoRa_setLowDaraRateOptimization(LoRa, (long)((1<<LoRa->spredingFactor)/((double)BW[LoRa->bandWidth])) > 16);
	}
	
	void LoRa_setSpreadingFactor(LoRa_t* LoRa, int SF){
		uint8_t read, data;
		
		if(SF>12) SF = 12;
		if(SF<7) SF = 7;
		read = LoRa_read(LoRa, RegModemConfig2);
		HAL_Delay(10);
		
		data = (SF << 4) + (read & 0x0F);
		LoRa_write(LoRa, RegModemConfig2, data);
		HAL_Delay(10);
		
		LoRa_setAutoLDO(LoRa);
	}
	
	
	
	
	uint16_t LoRa_init(LoRa_t* LoRa){
		uint8_t data;
		uint8_t read;
		
		if(LoRa_isvalid(LoRa)){
			//goto sleep mode
			LoRa_gotoMode(LoRa, SLEEP_MODE);
			HAL_Delay(10);
			
			//turn on LoRa mode
			read = LoRa_read(LoRa, RegOpMode);
			HAL_Delay(10);
			data = read | 0x80;
			LoRa_write(LoRa, RegOpMode, data);
			HAL_Delay(100);
			
			//set frequency
			LoRa_setFrequency(LoRa, LoRa->frequency);
			
			//set output power gain
			LoRa_setPower(LoRa, LoRa->power);
			
			//set over current protection
			LoRa_setOCP(LoRa, LoRa->overCurrentProtection);
			
			//set LNA gain
			LoRa_write(LoRa, RegLna, 0x23);
			
			//set spreading factor, CRC on, and Timeout Msb
			LoRa_setTOMsb_setCRCon(LoRa);
			LoRa_setSpreadingFactor(LoRa, LoRa->spredingFactor);
				
			//set Timeout Lsb
			LoRa_write(LoRa, RegLna, 0x23);
			
			//set bandwidth, coding rate and expilicit mode
			data = 0;
			data = (LoRa->bandWidth << 4) + (LoRa->crcRate << 1);
			LoRa_write(LoRa, RegModemConfig1, data);
			LoRa_setAutoLDO(LoRa);
			
			//set preamble
			LoRa_write(LoRa, RegPreambleMsb, LoRa->preamble >> 8);
			LoRa_write(LoRa, RegPreambleLsb, LoRa->preamble >> 0);
			
			//DIO mapping 
			read = LoRa_read(LoRa, RegDioMapping1);
			data = read | 0x3F;
			LoRa_write(LoRa, RegDioMapping1, data);
			
			//goto standby mode
			LoRa_gotoMode(LoRa, STNBY_MODE);
			LoRa->current_mode = STNBY_MODE;
			HAL_Delay(10);
			
			read = LoRa_read(LoRa, RegVersion);
			return (read == 0x12) ? LORA_OK : LORA_NOT_FOUND;
			
		}else{
			return LORA_UNAVAILABlE;
		}
	
	}
	
	
	void LoRa_startReceiving(LoRa_t* LoRa){
		LoRa_gotoMode(LoRa, RXCONTIN_MODE);
	}
	
	void LoRa_BurstWrite(LoRa_t* LoRa, uint8_t address, uint8_t* value, uint8_t length){
		uint8_t addr;
		addr = address | 0x80;
		
		HAL_GPIO_WritePin(LoRa->cs_port, LoRa->cs_pin, GPIO_PIN_RESET);
		
		HAL_SPI_Transmit(LoRa->SPIx, &addr, 1, 2000);
		while(HAL_SPI_GetState(LoRa->SPIx) != HAL_SPI_STATE_READY);
		HAL_SPI_Transmit(LoRa->SPIx, value, length, 2000);
		while(HAL_SPI_GetState(LoRa->SPIx) != HAL_SPI_STATE_READY);
		
		HAL_GPIO_WritePin(LoRa->cs_port, LoRa->cs_pin, GPIO_PIN_SET);
	}
	
	uint8_t LoRa_transmit(LoRa_t* LoRa, uint8_t* data_transmit, uint8_t length, uint16_t timeout){
		uint8_t read;
		
		int mode = LoRa->current_mode;
		LoRa_gotoMode(LoRa, SLEEP_MODE);
		read = LoRa_read(LoRa, RegFifoTxBaseAddr);
		LoRa_write(LoRa, RegFifoAddrPtr, read);
		LoRa_write(LoRa, RegPayloadLength, length);
		LoRa_BurstWrite(LoRa, RegFifo, data_transmit, length);
		LoRa_gotoMode(LoRa, TRANSMIT_MODE);
		
		while(1){
			read = LoRa_read(LoRa, RegIrqFlags);
			if((read & 0x08) != 0){
				LoRa_write(LoRa, RegIrqFlags, 0xFF);
				LoRa_gotoMode(LoRa, mode);
				return 1;
			}else{
				if(--timeout==0){
					LoRa_gotoMode(LoRa, mode);
					return 0;
				}
			}
			HAL_Delay(1);
		}
		
	}
	
	
	uint8_t LoRa_receive(LoRa_t* LoRa, uint8_t* data_receive, uint8_t length){
		uint8_t read;
		uint8_t number_of_bytes;
		uint8_t min = 0;
		
		for(int i=0; i<length; i++){
			data_receive[i] = 0;
		}
		LoRa_gotoMode(LoRa, STNBY_MODE);
		read = LoRa_read(LoRa, RegIrqFlags);
		if((read & 0x40) != 0){
			LoRa_write(LoRa, RegIrqFlags, 0xFF);
			number_of_bytes = LoRa_read(LoRa, RegRxNbBytes);
			read = LoRa_read(LoRa, RegFifoRxCurrentAddr);
			LoRa_write(LoRa, RegFifoAddrPtr, read);
			min = length >= number_of_bytes ? number_of_bytes : length;
			for(int i=0; i<min; i++){
				data_receive[i] = LoRa_read(LoRa, RegFifo);
			}
		}
		LoRa_gotoMode(LoRa, RXCONTIN_MODE);
		return min;
	}

	
	
	LoRa_t LoRa = {
		.SPIx = &hspi1,
		.cs_port = GPIOB,
		.cs_pin = GPIO_PIN_0,
		.reset_port = GPIOB,
		.reset_pin = GPIO_PIN_1,
		
		
		.frequency = 433,
		.spredingFactor = SF_7,
		.bandWidth = BW_125KHz,
		.crcRate = CR_4_5,
		.preamble = 10,
		.power = POWER_20db,
		.overCurrentProtection = 120,
	};
	
	uint8_t read_data[128];
	uint8_t send_data[128];
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
	LoRa_reset(&LoRa);
	LoRa_init(&LoRa);
	LoRa_startReceiving(&LoRa);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		//HAL_Delay(10);
		
		// RECEIVING DATA - - - - - - - - - - - - - - - - - - - - - - - -
		LoRa_receive(&LoRa, read_data, 128);
	
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_SET);

  /*Configure GPIO pins : PB0 PB1 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
