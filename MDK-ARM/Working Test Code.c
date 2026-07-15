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

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
// --- TM1637 Command Definitions ---
#define TM1637_CMD_DATA_FIXED  0x44  // Write to a specific address only
#define TM1637_CMD_DISPLAY_ON  0x88  // Base command to turn display on
#define TM1637_ADDR_BASE       0xC0  // Base address for GRID1

// --- Low-level GPIO Macros ---
#define CLK_HIGH()  HAL_GPIO_WritePin(GPIOB, SC_Pin, GPIO_PIN_SET)
#define CLK_LOW()   HAL_GPIO_WritePin(GPIOB, SC_Pin, GPIO_PIN_RESET)
#define DIO_HIGH()  HAL_GPIO_WritePin(GPIOB, DT_Pin, GPIO_PIN_SET)
#define DIO_LOW()   HAL_GPIO_WritePin(GPIOB, DT_Pin, GPIO_PIN_RESET)
#define READ_DIO()  HAL_GPIO_ReadPin(GPIOB, DT_Pin)
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim1;

// Maps Logical Position (0=Far Left, 3=Far Right) to the Physical Grid Addresses
const uint8_t TM1637_GridMap[4] = {2, 0, 1, 3};


/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
/* USER CODE BEGIN PFP */
void delay_us(uint16_t us);
void TM1637_Start(void);
void TM1637_Stop(void);
uint8_t TM1637_WriteByte(uint8_t data);
void TM1637_SetBrightness(uint8_t brightness);
void TM1637_WriteData(uint8_t grid_address, uint8_t segment_data);
void TM1637_DisplayDigit(uint8_t position, uint8_t digit, uint8_t show_colon);
void TM1637_DisplayInt(uint16_t number, uint8_t show_colon, uint8_t leading_zeros);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// --- Function to Read a Byte from the TM1637 ---
uint8_t TM1637_ReadByte(void) {
    uint8_t data = 0;

    // Release the data line so the TM1637 can take control of it
    DIO_HIGH(); 
    delay_us(2);

    // Read 8 bits, Least Significant Bit (LSB) first
    for (uint8_t i = 0; i < 8; i++) {
        CLK_LOW();
        delay_us(2);
        
        CLK_HIGH();
        delay_us(2);

        data >>= 1; // Shift the existing bits right
        
        // If the line is pulled HIGH by the resistor, register a 1
        if (READ_DIO()) {
            data |= 0x80; // Set the Most Significant Bit
        }
    }

    // 9th Clock Pulse: Master ACK
    CLK_LOW();
    DIO_LOW(); // STM32 pulls the line LOW to acknowledge receipt
    delay_us(2);
    CLK_HIGH();
    delay_us(2);
    CLK_LOW();
    
    // Release the data line again
    DIO_HIGH(); 
    delay_us(2);

    return data;
}

// --- High-Level Button Scan Function ---
#define TM1637_CMD_READ_KEYS 0x42

uint8_t TM1637_GetButton(void) {
    uint8_t key_code;

    TM1637_Start();
    TM1637_WriteByte(TM1637_CMD_READ_KEYS);
    key_code = TM1637_ReadByte();
    TM1637_Stop();

    return key_code;
}

// --- LED Shadow Registers ---
uint8_t TM1637_Grid4_State = 0x00;
uint8_t TM1637_Grid5_State = 0x00;

// --- High-Level LED Function ---
// led_number: 1 through 10
// state: 1 (ON) or 0 (OFF)
void TM1637_SetLED(uint8_t led_number, uint8_t state) {
    uint8_t target_grid = 0;
    uint8_t bit_mask = 0;

    // Map the human-readable LED number to the specific grid and bit
    switch(led_number) {
        // Grid 4 LEDs
        case 9: target_grid = 4; bit_mask = 0x04; break;
        case 3: target_grid = 4; bit_mask = 0x08; break;
        case 4: target_grid = 4; bit_mask = 0x10; break;
        case 5: target_grid = 4; bit_mask = 0x20; break;
        case 6: target_grid = 4; bit_mask = 0x80; break;
        
        // Grid 5 LEDs
        case 7:  target_grid = 5; bit_mask = 0x01; break;
        case 1:  target_grid = 5; bit_mask = 0x02; break;
        case 2:  target_grid = 5; bit_mask = 0x04; break;
        case 10: target_grid = 5; bit_mask = 0x08; break;
        case 8:  target_grid = 5; bit_mask = 0x40; break;
        
        default: return; // Invalid LED number
    }

    // Apply the bitmask to the shadow registers
    if (target_grid == 4) {
        if (state) TM1637_Grid4_State |= bit_mask;  // Turn ON
        else       TM1637_Grid4_State &= ~bit_mask; // Turn OFF
        
        TM1637_WriteData(4, TM1637_Grid4_State);
    } 
    else if (target_grid == 5) {
        if (state) TM1637_Grid5_State |= bit_mask;  // Turn ON
        else       TM1637_Grid5_State &= ~bit_mask; // Turn OFF
        
        TM1637_WriteData(5, TM1637_Grid5_State);
    }
}
// --- High-Level Button Mapper ---
// Returns 1-12 corresponding to K1-K12. Returns 0 if no button is pressed.
uint8_t TM1637_ReadMappedButton(void) {
    uint8_t raw_code = TM1637_GetButton();
    
    switch (raw_code) {
        case 239: return 1;  // K1 (Power / On-Off)
        case 247: return 2;  // K2 
        case 238: return 3;  // K3 
        case 245: return 4;  // K4 
        case 233: return 5;  // K5 
        case 236: return 6;  // K6 
        case 237: return 7;  // K7 
        case 235: return 8;  // K8 
        case 243: return 9;  // K9 (Down)
        case 234: return 10; // K10
        case 232: return 11; // K11
        case 244: return 12; // K12
        case 255: return 0;  // No button pressed
        default:  return 0;  // Ignore hardware glitches/bouncing
    }
}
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
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
	HAL_TIM_Base_Start(&htim1);
  /* USER CODE END 2 */
  HAL_TIM_Base_Start(&htim1);
  
  // 2. Wake up the display chip and set to max brightness (level 7)
  TM1637_SetBrightness(6);
  uint8_t blink_colon = 0; 
  uint16_t timer_count = 0;
	uint8_t active_button = 0;
  //uint8_t led_step = 0;
  uint8_t raw_button_code;
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

		// 1. Read the clean, mapped button state
      active_button = TM1637_ReadMappedButton();
      
      if (active_button > 0) {
          // A button is currently being held down
          
          // Display the button number (1 to 12)
          TM1637_DisplayInt(active_button, 0, 0);
          
          // Turn on a standalone LED just for visual flair (mapping 1-10)
          if (active_button <= 10) {
              TM1637_SetLED(active_button, 1);
          }
          
      } else {
          // No button is pressed. Clear the display and LEDs.
          TM1637_WriteData(TM1637_GridMap[0], 0x00); 
          TM1637_WriteData(TM1637_GridMap[1], 0x00); 
          TM1637_WriteData(TM1637_GridMap[2], 0x00); 
          TM1637_WriteData(TM1637_GridMap[3], 0x00);
          
          for (uint8_t i = 1; i <= 10; i++) {
              TM1637_SetLED(i, 0);
          }
      }
      
      // A 50-millisecond polling delay acts as a software debounce 
      // to help mitigate the flickering from those old oxidized switches.
      HAL_Delay(50);
		
    /* USER CODE BEGIN 3 */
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 80;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_SlaveConfigTypeDef sSlaveConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 80;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sSlaveConfig.SlaveMode = TIM_SLAVEMODE_DISABLE;
  sSlaveConfig.InputTrigger = TIM_TS_ITR0;
  if (HAL_TIM_SlaveConfigSynchro(&htim1, &sSlaveConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, SC_Pin|DT_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : SC_Pin DT_Pin */
  GPIO_InitStruct.Pin = SC_Pin|DT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

// --- Master Translation Arrays ---

// Custom Hexadecimal mapping for Digits 0-9
const uint8_t TM1637_DigitMap[10] = {
    0xFA, 0x82, 0xB9, 0xAB, 0xC3, 0x6B, 0x7B, 0xA2, 0xFB, 0xEB 
};

// --- High-Level Display Functions ---

void TM1637_DisplayDigit(uint8_t position, uint8_t digit, uint8_t show_colon) {
    if (position > 3 || digit > 9) return; 
    
    uint8_t hardware_grid = TM1637_GridMap[position];
    uint8_t segment_data = TM1637_DigitMap[digit];
    
    // Inject the Upper Dot (Grid 0 / Position 1)
    if (position == 1 && show_colon) {
        segment_data |= 0x04; 
    }
    
    // Inject the Lower Dot (Grid 1 / Position 2)
    if (position == 2 && show_colon) {
        segment_data |= 0x04; 
    }
    
    TM1637_WriteData(hardware_grid, segment_data);
}

// Master function to display an integer (0 to 9999) with optional colon
void TM1637_DisplayInt(uint16_t number, uint8_t show_colon, uint8_t leading_zeros) {
    if (number > 9999) return;
    
    uint8_t thousands = (number / 1000) % 10;
    uint8_t hundreds  = (number / 100) % 10;
    uint8_t tens      = (number / 10) % 10;
    uint8_t ones      = number % 10;
    
    // Handle the thousands digit (with optional zero-blanking)
    if (number < 1000 && !leading_zeros) {
        TM1637_WriteData(TM1637_GridMap[0], 0x00); 
    } else {
        TM1637_DisplayDigit(0, thousands, 0);
    }
    
    // Write remaining digits (passing show_colon to both middle digits!)
    TM1637_DisplayDigit(1, hundreds, show_colon);
    TM1637_DisplayDigit(2, tens, show_colon);
    TM1637_DisplayDigit(3, ones, 0);
}

// --- Microsecond Delay ---
void delay_us(uint16_t us) {
    __HAL_TIM_SET_COUNTER(&htim1, 0);
    while (__HAL_TIM_GET_COUNTER(&htim1) < us);
}

// --- TM1637 Protocol Primitives ---
void TM1637_Start(void) {
    CLK_HIGH();
    DIO_HIGH();
    delay_us(2);
    DIO_LOW();
    delay_us(2);
    CLK_LOW();
}

void TM1637_Stop(void) {
    CLK_LOW();
    delay_us(2);
    DIO_LOW();
    delay_us(2);
    CLK_HIGH();
    delay_us(2);
    DIO_HIGH();
}

uint8_t TM1637_WriteByte(uint8_t data) {
    uint8_t ack;
    
    // 1. Shift out 8 bits (Least Significant Bit first)
    for (uint8_t i = 0; i < 8; i++) {
        CLK_LOW();
        delay_us(2);
        
        if (data & 0x01) {
            DIO_HIGH();
        } else {
            DIO_LOW();
        }
        delay_us(2);
        
        CLK_HIGH();
        delay_us(2);
        
        data >>= 1; // Shift right to prepare the next bit
    }

    // 2. Listen for the ACK bit on the 9th clock pulse
    CLK_LOW();
    DIO_HIGH(); // Float the data line HIGH so the display chip can pull it LOW
    delay_us(2);
    
    CLK_HIGH();
    delay_us(2);
    
    ack = READ_DIO(); // If ack == 0, the chip successfully received the byte
    
    CLK_LOW();
    delay_us(2);

    return ack;
}

// --- Function to Set Brightness ---
// brightness level must be between 0 (lowest) and 7 (highest)
void TM1637_SetBrightness(uint8_t brightness) {
    TM1637_Start();
    // Bitwise OR the base ON command with the brightness level
    TM1637_WriteByte(TM1637_CMD_DISPLAY_ON | (brightness & 0x07));
    TM1637_Stop();
}

// --- Function to Write to a Specific Grid ---
// grid_address: 0 to 5 (corresponding to GRID1 to GRID6)
// segment_data: 8-bit map of which LEDs/Segments to turn on
void TM1637_WriteData(uint8_t grid_address, uint8_t segment_data) {
    
    // Packet 1: Data Command (Fixed Address)
    TM1637_Start();
    TM1637_WriteByte(TM1637_CMD_DATA_FIXED);
    TM1637_Stop();
    
    // Packet 2: Address + Data
    TM1637_Start();
    TM1637_WriteByte(TM1637_ADDR_BASE | (grid_address & 0x07));
    TM1637_WriteByte(segment_data);
    TM1637_Stop();
}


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
#ifdef USE_FULL_ASSERT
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
