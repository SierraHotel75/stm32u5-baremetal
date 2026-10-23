#include "stm32u585xx.h"

void delay_ms(uint32_t ms);

int main(void)
{
    /* Activation des horloges (RCC) */
    RCC->AHB2ENR1 |= RCC_AHB2ENR1_GPIOHEN;       // Horloge Port H (LED LD7 sur PH7)
    RCC->AHB2ENR1 |= RCC_AHB2ENR1_GPIOCEN;       // Horloge Port C (Bouton B3 sur PC13)
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN;        // Horloge TIM6 sur bus APB1

    /* Configuration de TIM6 (Anti-rebond asynchrone 50 ms) */
    TIM6->PSC = 3999;                           // 4 MHz / (3999 + 1) = 1 kHz (1 tick = 1 ms)
    TIM6->ARR = 49;                             // 50 ticks = 50 ms avant débordement
    TIM6->EGR = TIM_EGR_UG;                     // Force la mise à jour des registres actifs
    TIM6->SR = 0;                               // Efface le drapeau UIF généré par EGR
    TIM6->CR1 |= TIM_CR1_OPM;                   // Mode coup unique (One-Pulse Mode) : s'arrête tout seul
    TIM6->DIER |= TIM_DIER_UIE;                 // Autorise l'interruption sur débordement (UIE)
    NVIC_EnableIRQ(TIM6_IRQn);                  // Active l'interruption de TIM6 dans le NVIC

    /* Configuration des broches GPIO */
    GPIOH->MODER &= ~GPIO_MODER_MODE7;          // Efface les bits de mode de PH7
    GPIOH->MODER |= GPIO_MODER_MODE7_0;         // PH7 en mode Sortie numérique (01)
    GPIOC->MODER &= ~GPIO_MODER_MODE13;         // PC13 en mode Entrée numérique (00)

    /* Configuration de l'interruption externe (EXTI) */
    EXTI->EXTICR[3] |= EXTI_EXTICR4_EXTI13_1;   // Multiplexeur : relie PC13 à la ligne EXTI13
    EXTI->RTSR1 |= EXTI_RTSR1_RT13;             // Détecte le front montant (appui bouton vers 3.3V)
    EXTI->IMR1 |= EXTI_IMR1_IM13;               // Démasque l'interruption (ouvre la vanne)
    NVIC_EnableIRQ(EXTI13_IRQn);                // Active l'interruption EXTI13 dans le NVIC

    // Extinction initiale de la LED (logique inversée : BS7 = 3.3V = LED éteinte)
    GPIOH->BSRR = GPIO_BSRR_BS7;

    /* Boucle principale en veille passive */
    for (;;)
    {
        __WFI();                                // Le CPU dort à 0% de charge en attendant une interruption
    }
}

/* Routine de délai bloquant basée sur le SysTick */
void delay_ms(uint32_t ms)
{
    SysTick->VAL = 0;
    SysTick->LOAD = 3999;                       // 4000 ticks = 1 ms à 4 MHz
    SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
    for (volatile int i = 0; i < ms; i++)
    {
        SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0)
        {
        }
    }
}

/*
 * Gestionnaire d'interruption du bouton (PC13 / EXTI13) :
 * Déclenché instantanément au premier contact du doigt.
 */
void EXTI13_IRQHandler(void)
{
    EXTI->RPR1 = EXTI_RPR1_RPIF13;              // 1. Acquitte le front montant matériel
    GPIOH->ODR ^= GPIO_ODR_OD7;                 // 2. Bascule l'état de la LED
    EXTI->IMR1 &= ~EXTI_IMR1_IM13;              // 3. Coupe l'écoute pour masquer les rebonds mécaniques
    TIM6->CNT = 0;                              // 4. Remet le compteur du timer à zéro
    TIM6->CR1 |= TIM_CR1_CEN;                   // 5. Démarre le sablier matériel de 50 ms
}

/*
 * Gestionnaire d'interruption du timer (TIM6) :
 * Déclenché automatiquement 50 ms plus tard quand les rebonds ont cessé.
 */
void TIM6_IRQHandler(void)
{
    TIM6->SR = 0;                               // 1. Acquitte l'alarme du timer
    EXTI->RPR1 = EXTI_RPR1_RPIF13;              // 2. Purge les rebonds résiduels arrivés en sourdine
    EXTI->IMR1 |= EXTI_IMR1_IM13;               // 3. Rétablit l'écoute du bouton (prêt pour le prochain appui)
}