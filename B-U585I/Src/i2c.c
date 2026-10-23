#include "i2c.h"
#include "stm32u585xx.h"

void i2c1_init(void)
{
    /* Étape 1 : Horloges */
    RCC->AHB2ENR1|=RCC_AHB2ENR1_GPIOBEN;
    RCC->APB1ENR1|=RCC_APB1ENR1_I2C1EN;
    /* Étape 2 : Configuration des broches PB8 (SCL) et PB9 (SDA) */
    GPIOB->MODER&=~(GPIO_MODER_MODE8 | GPIO_MODER_MODE9);
    GPIOB->MODER|= (GPIO_MODER_MODE8_1 | GPIO_MODER_MODE9_1);
    GPIOB->AFR[1]|=(4UL<<GPIO_AFRH_AFSEL8_Pos)|(4UL<<GPIO_AFRH_AFSEL9_Pos);
    GPIOB->OTYPER|=(GPIO_OTYPER_OT8 | GPIO_OTYPER_OT9);

    GPIOB->PUPDR&=~(GPIO_PUPDR_PUPD8 | GPIO_PUPDR_PUPD9);
    GPIOB->PUPDR|=(GPIO_PUPDR_PUPD8_0 | GPIO_PUPDR_PUPD9_0);
    /* Étape 3 : Cadencement TIMINGR (100 kHz) */
    I2C1->TIMINGR=39;
    /* Étape 4 : Activation du périphérique I2C1 (CR1) */
}
