#include "stm32u585xx.h"

int main(void)
{
    /* 1. Activation de l'horloge du Port H */
    RCC->AHB2ENR1 |= RCC_AHB2ENR1_GPIOHEN;

   
    for (;;)
    {
        /* Boucle principale */
    }
}

