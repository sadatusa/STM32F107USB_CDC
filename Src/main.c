/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body - AHT15 Sensor Reading, UART & USB VCP Output
 ******************************************************************************
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "stm32f1xx_hal.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
#include "delay.h"
#include "usart.h"
#include "aht15.h"

/* Flash Emulated EEPROM Storage (Last 1KB Page of 64KB Flash: Page 63) */
#define FLASH_EEPROM_PAGE_ADDR  0x0800FC00UL
#define FLASH_EEPROM_MAGIC      0x55AA55AAUL

typedef struct {
    uint32_t magic;
    float hum_offset;
    float temp_offset;
} flash_config_t;

// Offset variables for Humidity and Temperature
static float hum_offset = 0.0f;
static float temp_offset = 0.0f;

// Command line buffer for incoming Serial commands
static char cmd_buf[64];
static uint8_t cmd_idx = 0;

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  HAL_RCC_OscConfig(&RCC_OscInitStruct);

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
  HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit);
}

/* Load saved offsets from internal Flash memory on boot */
static void load_flash_config(void)
{
    flash_config_t *cfg = (flash_config_t *)FLASH_EEPROM_PAGE_ADDR;
    if (cfg->magic == FLASH_EEPROM_MAGIC) {
        hum_offset = cfg->hum_offset;
        temp_offset = cfg->temp_offset;
    } else {
        hum_offset = 0.0f;
        temp_offset = 0.0f;
    }
}

/* Save current offsets into internal Flash memory (Page 63) */
static void save_flash_config(float h_off, float t_off)
{
    HAL_FLASH_Unlock();

    // Erase Flash Page 63
    FLASH_EraseInitTypeDef erase;
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = FLASH_EEPROM_PAGE_ADDR;
    erase.NbPages = 1;

    uint32_t page_error = 0;
    if (HAL_FLASHEx_Erase(&erase, &page_error) == HAL_OK) {
        // Write Magic (32-bit word)
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, FLASH_EEPROM_PAGE_ADDR, FLASH_EEPROM_MAGIC);

        // Write hum_offset (32-bit float word)
        uint32_t h_raw;
        memcpy(&h_raw, &h_off, sizeof(float));
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, FLASH_EEPROM_PAGE_ADDR + 4, h_raw);

        // Write temp_offset (32-bit float word)
        uint32_t t_raw;
        memcpy(&t_raw, &t_off, sizeof(float));
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, FLASH_EEPROM_PAGE_ADDR + 8, t_raw);

        hum_offset = h_off;
        temp_offset = t_off;
    }

    HAL_FLASH_Lock();
}

/* Sends string buffer simultaneously to both UART1 and USB Serial (VCP) */
static void send_log(const char *str)
{
    if (!str || !*str) return;
    
    // 1. Transmit to UART1 (PA9 TX)
    usart1_send_string(str);

    // 2. Transmit to USB Virtual COM Port (COM18)
    CDC_Transmit_FS((uint8_t *)str, (uint16_t)strlen(str));
}

/* Lightweight float parser for "+01.0" or "-01.0" formats */
static float parse_float(const char *s, const char **next)
{
    if (!s) return 0.0f;
    
    // Skip leading spaces
    while (*s == ' ') s++;

    float sign = 1.0f;
    if (*s == '-') {
        sign = -1.0f;
        s++;
    } else if (*s == '+') {
        s++;
    }

    float val = 0.0f;
    while (*s >= '0' && *s <= '9') {
        val = val * 10.0f + (float)(*s - '0');
        s++;
    }

    if (*s == '.') {
        s++;
        float div = 10.0f;
        while (*s >= '0' && *s <= '9') {
            val += (float)(*s - '0') / div;
            div *= 10.0f;
            s++;
        }
    }

    if (next) *next = s;
    return val * sign;
}

/* Process incoming command bytes from USB Serial / UART */
static void process_cmd_char(char c)
{
    if (c == '\r' || c == '\n') {
        if (cmd_idx > 0) {
            cmd_buf[cmd_idx] = '\0';

            // Check if command starts with @@
            if (cmd_buf[0] == '@' && cmd_buf[1] == '@') {
                if (cmd_buf[2] == '?') {
                    // Query Command: @@?
                    char reply[128];
                    snprintf(reply, sizeof(reply),
                             "\r\n[CONFIG] Saved Offsets -> Hum Offset: %+.1f %%, Temp Offset: %+.1f degC\r\n\r\n",
                             hum_offset, temp_offset);
                    send_log(reply);
                } else {
                    // Offset Update Command: @@+01.0+01.0 or @@-01.0-01.0
                    const char *ptr = cmd_buf + 2;
                    float h_off = parse_float(ptr, &ptr);
                    float t_off = parse_float(ptr, NULL);

                    // Save new offsets permanently into Internal Flash (Page 63)
                    save_flash_config(h_off, t_off);

                    char reply[128];
                    snprintf(reply, sizeof(reply),
                             "\r\n[CONFIG] Offset Saved to Flash -> Hum Offset: %+.1f %%, Temp Offset: %+.1f degC\r\n\r\n",
                             hum_offset, temp_offset);
                    send_log(reply);
                }
            }
            cmd_idx = 0;
        }
    } else if (cmd_idx < sizeof(cmd_buf) - 1) {
        cmd_buf[cmd_idx++] = c;
    }
}

/* Poll incoming data from USB CDC VCP and UART1 */
static void poll_serial_rx(void)
{
    // 1. Check USB Serial (COM18) RX Buffer
    uint16_t avail = CDC_GetRxBufferBytesAvailable_FS();
    if (avail > 0) {
        uint8_t rx_char;
        while (CDC_ReadRxBuffer_FS(&rx_char, 1) == USB_CDC_RX_BUFFER_OK) {
            process_cmd_char((char)rx_char);
        }
    }

    // 2. Check UART1 RX Register
    if (USART1->SR & USART_SR_RXNE) {
        char c = (char)(USART1->DR & 0xFF);
        process_cmd_char(c);
    }
}

int main(void)
{
    // Reset of all peripherals, Initializes the Flash interface and SysTick
    HAL_Init();

    // Configure the system clock to 72 MHz (HSE 8 MHz * 9) and USB Clock 48 MHz
    SystemClock_Config();

    // Load saved offsets from Internal Flash EEPROM
    load_flash_config();

    // Initialize delay utility & USART1
    delay_init(72000000UL);
    usart1_init(72000000UL, 115200UL);

    // Initialize USB Device (VCP CDC)
    MX_USB_DEVICE_Init();

    HAL_Delay(500); // Short delay for USB host enumeration

    // Welcome banner over UART and USB VCP
    send_log("\r\n========================================\r\n");
    send_log("   STM32F103 AHT15 Temperature & Humidity\r\n");
    send_log("   Output: UART1 & USB Virtual COM Port   \r\n");
    send_log("   Set Format:  @@+01.0+01.0 / @@-01.0-01.0\r\n");
    send_log("   Query Cmd:   @@?\r\n");
    send_log("========================================\r\n");

    // Print active offsets loaded from Flash
    char init_buf[128];
    snprintf(init_buf, sizeof(init_buf), "[CONFIG] Loaded Offsets -> Hum Offset: %+.1f %%, Temp Offset: %+.1f degC\r\n",
             hum_offset, temp_offset);
    send_log(init_buf);

    // Initialize AHT15 Sensor
    if (aht15_init() != 0) {
        send_log("[ERROR] AHT15 Sensor initialization failed!\r\n");
    } else {
        send_log("[SUCCESS] AHT15 Sensor initialized successfully.\r\n");
    }

    float raw_humidity = 0.0f;
    float raw_temperature = 0.0f;
    char buffer[128];
    uint32_t last_sample_time = HAL_GetTick();

    /* Loop forever */
    while (1) {
        // Continuously poll incoming USB Serial / UART command bytes
        poll_serial_rx();

        // Sample and report sensor data every 2000 ms non-blockingly
        if ((HAL_GetTick() - last_sample_time) >= 2000) {
            last_sample_time = HAL_GetTick();

            int status = aht15_read(&raw_humidity, &raw_temperature);
            if (status == 0) {
                // If raw readings are 0.0% / -50.0°C (produced when SDA line is disconnected)
                if (raw_humidity == 0.0f && raw_temperature == -50.0f) {
                    send_log("Sensor Error (Code 0): SDA Disconnected\r\n");
                } else {
                    float final_hum = raw_humidity + hum_offset;
                    float final_temp = raw_temperature + temp_offset;

                    snprintf(buffer, sizeof(buffer),
                             "Hum: %.2f %%RH | Temp: %.2f degC\r\n",
                             final_hum, final_temp);
                    send_log(buffer);
                }
            } else if (status == -1) {
                send_log("Sensor Error (Code -1): SCL Disconnected\r\n");
            } else if (status == -2) {
                send_log("Sensor Error (Code -2): SDA SCL Disconnected\r\n");
            } else if (status == -3) {
                send_log("Sensor Error (Code -3): SDA SCL Disconnected\r\n");
            } else {
                snprintf(buffer, sizeof(buffer), "Sensor Error (Code %d): SDA SCL Disconnected\r\n", status);
                send_log(buffer);
            }
        }
    }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
