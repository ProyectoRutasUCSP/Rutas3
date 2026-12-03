
#include "us100.h"

static TIM_HandleTypeDef htim2;

static uint32_t US100_TimeUs(void)
{
    return __HAL_TIM_GET_COUNTER(&htim2);
}

static void US100_DelayUs(uint32_t us)
{
    uint32_t inicio = US100_TimeUs();
    while ((uint32_t)(US100_TimeUs() - inicio) < us)
    {
    }
}

HAL_StatusTypeDef US100_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    uint32_t reloj_timer;

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_0;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_LOW;
    HAL_GPIO_Init(GPIOC, &gpio);

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);

    gpio.Pin = GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(GPIOC, &gpio);

    reloj_timer = HAL_RCC_GetPCLK1Freq();

    if ((RCC->CFGR & RCC_CFGR_PPRE1) != 0U)
    {
        reloj_timer *= 2U;
    }

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = (reloj_timer / 1000000U) - 1U;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 0xFFFFFFFFU;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
    {
        return HAL_ERROR;
    }

    if (HAL_TIM_Base_Start(&htim2) != HAL_OK)
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

uint32_t US100_ReadMicroseconds(void)
{
    uint32_t inicio;
    uint32_t subida;

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
    US100_DelayUs(3);

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
    US100_DelayUs(10);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);

    inicio = US100_TimeUs();

    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_1) == GPIO_PIN_RESET)
    {
        if ((uint32_t)(US100_TimeUs() - inicio) >= 30000U)
        {
            return 0;
        }
    }

    subida = US100_TimeUs();

    while (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_1) == GPIO_PIN_SET)
    {
        if ((uint32_t)(US100_TimeUs() - subida) >= 30000U)
        {
            return 0;
        }
    }

    return (uint32_t)(US100_TimeUs() - subida);
}
