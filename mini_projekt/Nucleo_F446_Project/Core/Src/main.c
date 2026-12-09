#include "main.h"
#include "i2c.h"
#include "OLED.h"
#include <stdio.h>
#include <string.h>

#define SERVO_OFF 1000U
#define SERVO_ON  2000U

static uint32_t startTime;
static uint32_t lastUpdate;

void SystemClock_Config(void);
void Error_Handler(void);
static void Servo_Init(void);
static void UART3_Init(void);
static void UART3_Send(const char *text);
static void OLED_Show(uint8_t angle, GPIO_PinState sw);

static void Servo_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    GPIOA->MODER &= ~(3U << (6U * 2U));
    GPIOA->MODER |=  (2U << (6U * 2U));
    GPIOA->OTYPER &= ~(1U << 6U);
    GPIOA->PUPDR &= ~(3U << (6U * 2U));
    GPIOA->AFR[0] &= ~(0xFU << (6U * 4U));
    GPIOA->AFR[0] |=  (2U << (6U * 4U));

    GPIOC->MODER &= ~(3U << (7U * 2U));
    GPIOC->PUPDR &= ~(3U << (7U * 2U));
    GPIOC->PUPDR |=  (1U << (7U * 2U));

    TIM3->CR1 = 0;
    TIM3->PSC = 83;
    TIM3->ARR = 19999;
    TIM3->CCR1 = SERVO_OFF;
    TIM3->CCMR1 &= ~(7U << 4U);
    TIM3->CCMR1 |= (6U << 4U) | (1U << 3U);
    TIM3->CCER |= 1U;
    TIM3->CR1 |= (1U << 7U);
    TIM3->EGR = 1U;
    TIM3->CR1 |= 1U;
}

static void UART3_Init(void)
{
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_USART3_CLK_ENABLE();

    GPIOD->MODER &= ~((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOD->MODER |=  ((2U << (8U * 2U)) | (2U << (9U * 2U)));
    GPIOD->OTYPER &= ~((1U << 8U) | (1U << 9U));
    GPIOD->PUPDR &= ~((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOD->PUPDR |=  ((1U << (8U * 2U)) | (1U << (9U * 2U)));
    GPIOD->OSPEEDR |= ((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOD->AFR[1] &= ~((0xFU << 0U) | (0xFU << 4U));
    GPIOD->AFR[1] |=  ((7U << 0U) | (7U << 4U));

    USART3->CR1 = 0;
    USART3->CR2 = 0;
    USART3->CR3 = 0;
    USART3->BRR = 365U;
    USART3->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

static void UART3_Send(const char *text)
{
    while (*text != '\0')
    {
        while ((USART3->SR & USART_SR_TXE) == 0U) {}
        USART3->DR = (uint8_t)(*text++);
    }
    while ((USART3->SR & USART_SR_TC) == 0U) {}
}

static void OLED_Show(uint8_t angle, GPIO_PinState sw)
{
    char line[24];

    OLED_Fill(BLACK);
    OLED_SetCursor(0, 0);
    OLED_WriteString("STM32 F446ZE", Font_7x10, WHITE);
    OLED_SetCursor(0, 16);
    OLED_WriteString("SERVO CONTROL", Font_6x8, WHITE);

    (void)snprintf(line, sizeof(line), "Position: %u deg", angle);
    OLED_SetCursor(0, 28);
    OLED_WriteString(line, Font_6x8, WHITE);

    OLED_SetCursor(0, 39);
    OLED_WriteString(sw == GPIO_PIN_RESET ? "Switch: ON" : "Switch: OFF", Font_6x8, WHITE);

    (void)snprintf(line, sizeof(line), "Time: %lu s",
                   (unsigned long)((HAL_GetTick() - startTime) / 1000U));
    OLED_SetCursor(0, 51);
    OLED_WriteString(line, Font_6x8, WHITE);
    OLED_UpdateScreen();
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    Servo_Init();
    MX_I2C2_Init();
    UART3_Init();
    OLED_Init();

    startTime = HAL_GetTick();
    lastUpdate = startTime;

    UART3_Send("STM32 F446ZE STARTED\r\n");
    UART3_Send("Time_s,ServoAngle_deg,Switch\r\n");

    OLED_Fill(BLACK);
    OLED_UpdateScreen();

    while (1)
    {
        GPIO_PinState switchState = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_7);
        uint8_t servoAngle;

        if (switchState == GPIO_PIN_RESET)
        {
            TIM3->CCR1 = SERVO_ON;
            servoAngle = 90U;
        }
        else
        {
            TIM3->CCR1 = SERVO_OFF;
            servoAngle = 0U;
        }

        if ((HAL_GetTick() - lastUpdate) >= 500U)
        {
            char message[48];
            uint32_t elapsed = (HAL_GetTick() - startTime) / 1000U;
            lastUpdate = HAL_GetTick();

            OLED_Show(servoAngle, switchState);
            (void)snprintf(message, sizeof(message), "%lu,%u,%u\r\n",
                           (unsigned long)elapsed,
                           servoAngle,
                           (switchState == GPIO_PIN_RESET) ? 1U : 0U);
            UART3_Send(message);
        }
        HAL_Delay(20U);
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 4;
    RCC_OscInitStruct.PLL.PLLN = 168;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 7;
    RCC_OscInitStruct.PLL.PLLR = 2;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
        Error_Handler();

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                 RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
        Error_Handler();
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {}
}
