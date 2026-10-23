# Fiche de Reprise : Interruptions Bare-Metal sur STM32U5

Ce document récapitule l'architecture matérielle configurée pendant la session, l'état exact du code, et la marche à suivre immédiate dès votre retour sur PC.

---

## 1. Vue d'ensemble du pipeline matériel configuré

Le signal électrique suit un cheminement précis depuis le doigt jusqu'au cœur ARM :

```mermaid
graph TD
    A["Bouton B3 (PC13) - Appui physique"] -->|Transition 0V à 3.3V| B["Port GPIOC (Horloge RCC_AHB2ENR1_GPIOCEN)"]
    B -->|Mode Entrée 00 dans MODER| C["Multiplexeur EXTI (EXTI->EXTICR[3] = 2)"]
    C -->|Ligne EXTI13 sélectionnée| D["Détecteur de front (EXTI->RTSR1 |= RT13)"]
    D -->|Drapeau levé dans EXTI->RPR1| E["Porte d'autorisation (EXTI->IMR1 |= IM13)"]
    E -->|Signal propagé| F["Vecteur NVIC (NVIC_EnableIRQ EXTI13_IRQn)"]
    F -->|Interruption du CPU| G["Fonction EXTI13_IRQHandler()"]
    G -->|1. Acquittement matériel| H["EXTI->RPR1 = EXTI_RPR1_RPIF13 (rc_w1)"]
    G -->|2. Action visuelle| I["GPIOH->ODR ^= GPIO_ODR_OD7 (Toggle LED)"]
```

---

## 2. Décomposition ligne par ligne du code dans `main.c`

Fichier source : [main.c](file:///workspaces/stm32u5-baremetal/B-U585I/Src/main.c)

```c
/* 1. Alimentation des périphériques GPIO */
RCC->AHB2ENR1 |= RCC_AHB2ENR1_GPIOHEN;       // Horloge du Port H (LED verte LD7 sur PH7)
RCC->AHB2ENR1 |= RCC_AHB2ENR1_GPIOCEN;       // Horloge du Port C (Bouton B3 sur PC13)

/* 2. Configuration des modes d'entrées/sorties */
GPIOH->MODER &= ~GPIO_MODER_MODE7;          // Efface les bits de mode de PH7
GPIOH->MODER |= GPIO_MODER_MODE7_0;         // PH7 en mode Sortie numérique (01)
GPIOC->MODER &= ~GPIO_MODER_MODE13;         // PC13 en mode Entrée numérique (00)

/* 3. Aiguillage et armement de l'interruption EXTI */
EXTI->EXTICR[3] |= EXTI_EXTICR4_EXTI13_1;   // Connecte PC13 au canal EXTI13 (valeur 2 = Port C)
EXTI->RTSR1     |= EXTI_RTSR1_RT13;         // Active la détection sur front montant (0V -> 3.3V)
EXTI->IMR1      |= EXTI_IMR1_IM13;          // Démasque l'interruption (ouvre la vanne vers le NVIC)

/* 4. Activation au niveau du cœur ARM */
NVIC_EnableIRQ(EXTI13_IRQn);                // Autorise le contrôleur d'interruption n°24

/* 5. Boucle principale passive */
for (;;)
{
    __WFI();                                // Le CPU dort en basse consommation en attendant une alerte
}
```

### La Routine de Service d'Interruption (ISR)

```c
void EXTI13_IRQHandler(void)
{
    // Acquittement matériel obligatoire (rc_w1 : Read/Clear by Write 1)
    EXTI->RPR1 = EXTI_RPR1_RPIF13;

    // Basculement de l'état de la broche PH7 (LED verte)
    GPIOH->ODR ^= GPIO_ODR_OD7;
}
```

---

## 3. Les 4 concepts clés à retenir

1. **Architecture événementielle vs Polling** :
   * Le CPU ne gaspille aucun cycle à surveiller la broche en boucle.
   * `__WFI()` endort le processeur à 0% de charge ; le matériel le réveille en quelques nanosecondes dès l'appui.
2. **Le tandem RTSR1 / IMR1** :
   * `RTSR1` détecte l'événement électrique et arme le drapeau dans `RPR1`.
   * `IMR1` est une vanne de sécurité : si elle vaut 0, le drapeau se lève mais le CPU n'est pas dérangé.
3. **Mécanisme atomique `rc_w1`** :
   * Écrire `1` sur un bit dans `RPR1` efface ce drapeau précis sans risquer d'effacer les autres interruptions simultanées (aucun risque de course critique).
4. **Rebond mécanique (*contact bounce*)** :
   * Les lames métalliques du bouton vibrent pendant 5 à 20 ms.
   * L'EXTI étant ultra-rapide, il capture 10 à 30 interruptions pour un seul appui humain, rendant le basculement de la LED apparemment aléatoire sans filtrage logiciel.

---

## 4. Ce qu'il reste à faire à votre retour (Section 3, Étapes 4 et 5)

* **Étape 4 [10 min] : Anti-rebond logique**
  * Concevoir un filtre temporel : mémoriser l'instant du premier appui (ou désactiver temporairement l'interruption) et ignorer tout nouvel événement pendant ~50 ms.
* **Étape 5 [10 min] : Anti-rebond implémentation**
  * Intégrer cette logique dans le code et flasher la carte pour obtenir un allumage/extinction 100% stable à chaque pression.
