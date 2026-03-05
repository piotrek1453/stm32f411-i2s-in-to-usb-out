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
#include "dma.h"
#include "i2s.h"
#include "tim.h"
#include "usb_otg.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stddef.h>
#include "tusb.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define USB_AUDIO_BYTES_PER_SAMPLE 3u
#define I2S_WORDS_PER_SLOT 2u
#define I2S_MONO_SLOT_STEP 2u
#define I2S_MONO_SLOT_INDEX 0u
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint16_t audio_buffer[AUDIO_BUFFER_SIZE * 2];
static uint8_t usb_audio_packet[(AUDIO_BUFFER_SIZE / I2S_MONO_SLOT_STEP) * USB_AUDIO_BYTES_PER_SAMPLE];
static bool mute[CFG_TUD_AUDIO_FUNC_1_N_CHANNELS_TX + 1];
static int16_t volume[CFG_TUD_AUDIO_FUNC_1_N_CHANNELS_TX + 1];
static uint32_t sample_rate_hz = CFG_TUD_AUDIO_FUNC_1_SAMPLE_RATE;
static uint8_t clock_valid = 1;
static audio20_control_range_4_n_t(1) sample_rate_range;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void USB_Audio_SendSamples(const uint16_t *words, size_t halfword_count);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void USB_Audio_SendSamples(const uint16_t *words, size_t halfword_count)
{
  if (!tud_audio_mounted())
  {
    return;
  }

  size_t out = 0;

  size_t slot_count = halfword_count / I2S_WORDS_PER_SLOT;
  for (size_t slot = I2S_MONO_SLOT_INDEX; slot < slot_count; slot += I2S_MONO_SLOT_STEP)
  {
    size_t base = slot * I2S_WORDS_PER_SLOT;

    // STM32 I2S DMA in 24-bit mode stores one slot as two 16-bit words.
    // Rebuild signed S24 sample and keep one slot (mono) to match 48 kHz endpoint.
    uint16_t msb16 = words[base + 0];
    uint16_t lsb8padded = words[base + 1];
    int32_t s24 = ((int32_t)(int16_t)msb16 << 8) | (int32_t)(lsb8padded >> 8);

    usb_audio_packet[out++] = (uint8_t)(s24 & 0xFF);
    usb_audio_packet[out++] = (uint8_t)((s24 >> 8) & 0xFF);
    usb_audio_packet[out++] = (uint8_t)((s24 >> 16) & 0xFF);
  }

  (void)tud_audio_write(usb_audio_packet, (uint16_t)out);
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
  MX_DMA_Init();
  MX_I2S3_Init();
  MX_TIM2_Init();
  MX_USB_OTG_FS_PCD_Init();
  /* USER CODE BEGIN 2 */
  tusb_init();
  sample_rate_range.wNumSubRanges = 1;
  sample_rate_range.subrange[0].bMin = CFG_TUD_AUDIO_FUNC_1_SAMPLE_RATE;
  sample_rate_range.subrange[0].bMax = CFG_TUD_AUDIO_FUNC_1_SAMPLE_RATE;
  sample_rate_range.subrange[0].bRes = 0;
  HAL_TIM_Base_Start_IT(&htim2);
  HAL_I2S_Receive_DMA(&hi2s3, audio_buffer, AUDIO_BUFFER_SIZE);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    tud_task();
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 384;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 8;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enables the Clock Security System
  */
  HAL_RCC_EnableCSS();
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance == TIM2) {
    HAL_GPIO_TogglePin(LED_OUT_GPIO_Port, LED_OUT_Pin);
  }
}

void HAL_I2S_RxHalfCpltCallback(I2S_HandleTypeDef *hi2s)
{
  if (hi2s->Instance == SPI3)
  {
    USB_Audio_SendSamples(&audio_buffer[0], AUDIO_BUFFER_SIZE);
  }
}

void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef *hi2s)
{
  if (hi2s->Instance == SPI3)
  {
    USB_Audio_SendSamples(&audio_buffer[AUDIO_BUFFER_SIZE], AUDIO_BUFFER_SIZE);
  }
}

bool tud_audio_set_req_ep_cb(uint8_t rhport, tusb_control_request_t const *p_request, uint8_t *pBuff)
{
  (void) rhport;
  (void) p_request;
  (void) pBuff;
  return false;
}

bool tud_audio_set_req_itf_cb(uint8_t rhport, tusb_control_request_t const *p_request, uint8_t *pBuff)
{
  (void) rhport;
  (void) p_request;
  (void) pBuff;
  return false;
}

bool tud_audio_set_req_entity_cb(uint8_t rhport, tusb_control_request_t const *p_request, uint8_t *pBuff)
{
  (void) rhport;

  uint8_t channel_num = TU_U16_LOW(p_request->wValue);
  uint8_t ctrl_sel = TU_U16_HIGH(p_request->wValue);
  uint8_t entity_id = TU_U16_HIGH(p_request->wIndex);

  TU_VERIFY(p_request->bRequest == AUDIO20_CS_REQ_CUR);

  if (entity_id == 2)
  {
    switch (ctrl_sel)
    {
      case AUDIO20_FU_CTRL_MUTE:
        TU_VERIFY(p_request->wLength == sizeof(audio20_control_cur_1_t));
        mute[channel_num] = ((audio20_control_cur_1_t *) pBuff)->bCur;
        return true;

      case AUDIO20_FU_CTRL_VOLUME:
        TU_VERIFY(p_request->wLength == sizeof(audio20_control_cur_2_t));
        volume[channel_num] = (int16_t) ((audio20_control_cur_2_t *) pBuff)->bCur;
        return true;

      default:
        return false;
    }
  }

  if (entity_id == 4 && ctrl_sel == AUDIO20_CS_CTRL_SAM_FREQ)
  {
    TU_VERIFY(p_request->wLength == sizeof(sample_rate_hz));
    sample_rate_hz = *(uint32_t const *) pBuff;
    return true;
  }

  return false;
}

bool tud_audio_get_req_ep_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
  (void) rhport;
  (void) p_request;
  return false;
}

bool tud_audio_get_req_itf_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
  (void) rhport;
  (void) p_request;
  return false;
}

bool tud_audio_get_req_entity_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
  uint8_t channel_num = TU_U16_LOW(p_request->wValue);
  uint8_t ctrl_sel = TU_U16_HIGH(p_request->wValue);
  uint8_t entity_id = TU_U16_HIGH(p_request->wIndex);

  if (entity_id == 1 && ctrl_sel == AUDIO20_TE_CTRL_CONNECTOR)
  {
    audio20_desc_channel_cluster_t ret = {
      .bNrChannels = CFG_TUD_AUDIO_FUNC_1_N_CHANNELS_TX,
      .bmChannelConfig = 0,
      .iChannelNames = 0,
    };
    return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &ret, sizeof(ret));
  }

  if (entity_id == 2)
  {
    if (ctrl_sel == AUDIO20_FU_CTRL_MUTE)
    {
      return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &mute[channel_num], 1);
    }

    if (ctrl_sel == AUDIO20_FU_CTRL_VOLUME)
    {
      if (p_request->bRequest == AUDIO20_CS_REQ_CUR)
      {
        return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &volume[channel_num], sizeof(volume[channel_num]));
      }

      if (p_request->bRequest == AUDIO20_CS_REQ_RANGE)
      {
        audio20_control_range_2_n_t(1) vol_range;
        vol_range.wNumSubRanges = 1;
        vol_range.subrange[0].bMin = -128;
        vol_range.subrange[0].bMax = 0;
        vol_range.subrange[0].bRes = 1;
        return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &vol_range, sizeof(vol_range));
      }
    }
  }

  if (entity_id == 4)
  {
    if (ctrl_sel == AUDIO20_CS_CTRL_SAM_FREQ)
    {
      if (p_request->bRequest == AUDIO20_CS_REQ_CUR)
      {
        return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &sample_rate_hz, sizeof(sample_rate_hz));
      }

      if (p_request->bRequest == AUDIO20_CS_REQ_RANGE)
      {
        return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &sample_rate_range, sizeof(sample_rate_range));
      }
    }

    if (ctrl_sel == AUDIO20_CS_CTRL_CLK_VALID)
    {
      return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &clock_valid, sizeof(clock_valid));
    }
  }

  return false;
}

bool tud_audio_set_itf_close_ep_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
  (void) rhport;
  (void) p_request;
  return true;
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
  while (1) {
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
  /* User can add his own implementation to report the file name and line
     number, ex: printf("Wrong parameters value: file %s on line %d\r\n", file,
     line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
