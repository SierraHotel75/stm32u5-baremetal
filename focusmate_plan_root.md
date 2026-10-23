# Focusmate Schedule: STM32U5 Firmware to AI

Ce plan d'environ 15 heures est structuré pour vous amener vers votre objectif de **C**urriculum **V**itae (**CV**). Il intègre explicitement les frictions inhérentes à la programmation sur un **M**icro**C**ontroller **U**nit (**MCU**).

## Phase 1 : Bare-Metal & Interruptions (Découpée en micro-tâches de 5-10 min)
*L'objectif est de maîtriser le matériel avant d'ajouter un **R**eal-**T**ime **O**perating **S**ystem (**RTOS**).*

**1. Setup & Bare-Metal Refactoring (Terminé ! 🎉)**
*   [x] [10 min] Refactoring : déplacer la fonction `delay_ms` et nettoyer le `main`.
*   [x] [10 min] SysTick : configurer `LOAD` et `VAL`.
*   [x] [10 min] SysTick : configurer l'horloge et l'activation dans `CTRL`.
*   [x] [10 min] Boucle de contrôle : implémenter le `while` avec le masque de drapeau.

**2. NVIC Configuration & EXTI Setup**
*   [x] [5 min] Câblage GPIO : Trouver la broche du bouton dans la documentation et activer son horloge RCC.
*   [x] [10 min] Mode GPIO : Configurer le registre `MODER` de la broche en mode "Input" numérique.
*   [x] [5 min] Aiguillage EXTI : Connecter la broche GPIO à la ligne EXTI via le multiplexeur `EXTICR`.
*   [x] [5 min] Déclencheur EXTI : Configurer le front de détection (montant ou descendant) dans `FTSR`/`RTSR` et retirer le masque dans `IMR`.
*   [x] [5 min] Activation NVIC : Activer la ligne d'interruption globale dans le NVIC via la fonction CMSIS `NVIC_EnableIRQ()`.

**3. Interrupt Debugging & Debouncing**
*   [x] [10 min] Fonction ISR : Déclarer la fonction `EXTIxx_IRQHandler` et y écrire le code pour acquitter (effacer) le drapeau matériel.
*   [x] [10 min] Test visuel : Ajouter le basculement (toggle) de la LED dans l'ISR et flasher la carte.
*   [x] [5 min] Analyse du rebond : Observer physiquement les déclenchements multiples (rebond mécanique) lors d'un seul appui.
*   [x] [10 min] Anti-rebond (Logique) : Concevoir une logique logicielle (ex: ignorer les appuis pendant 50ms) pour filtrer les rebonds.
*   [x] [10 min] Anti-rebond (Implémentation) : Intégrer cette logique logicielle dans l'ISR et valider la fiabilité.

**4. Timer Peripheral Initialization**
*   [x] [5 min] Choix du Timer : Identifier un Timer matériel basique (ex: TIM6), activer son horloge RCC et lire sa documentation.
*   [x] [10 min] Paramétrage TIM : Calculer et configurer le `PSC` (Prescaler) et le `ARR` (Auto-Reload) pour obtenir une base de temps de 1ms.
*   [x] [10 min] Démarrage TIM : Activer le compteur du Timer et l'utiliser pour un délai non-bloquant.

## Phase 2 : Communication & Capteurs (3h45)
*Développement des **H**ardware **A**bstraction **L**ayer (**HAL**) et **L**ow **L**ayer (**LL**) personnalisés.*

*   **[50 min] I2C Bus Initialization**
    *   *Friction attendue :* Configuration des résistances de tirage (pull-up) sur le bus **I**nter-**I**ntegrated **C**ircuit (**I2C**).
    *   *Description :* Paramétrage des registres d'horloge et des broches **G**eneral **P**urpose **I**nput/**O**utput (**GPIO**) pour l'I2C.
*   **[50 min] Logic Analyzer Setup & Signal Verification**
    *   *Friction attendue :* Prise en main de l'outil d'analyse logique.
    *   *Description :* Branchement de l'analyseur logique pour vérifier visuellement les trames I2C envoyées par le microcontrôleur.
*   **[50 min] I2C Sensor Reading (Blocking)**
    *   *Description :* Écriture d'un pilote LL pour interroger un capteur de manière bloquante.
*   **[25 min] SPI Initialization**
    *   *Description :* Configuration du bus **S**erial **P**eripheral **I**nterface (**SPI**) pour une communication haute vitesse.
*   **[50 min] Sensor Abstraction API**
    *   *Description :* Création d'une **A**pplication **P**rogramming **I**nterface (**API**) unifiée pour lire les capteurs.

## Phase 3 : Architecture Concurrente (4h10)
*Passage à une architecture préemptive.*

*   **[50 min] RTOS Porting & CMSIS-V2 Wrapper**
    *   *Friction attendue :* Conflits avec les gestionnaires d'exceptions système.
    *   *Description :* Intégration des sources FreeRTOS et configuration du wrapper CMSIS-V2.
*   **[25 min] Task Creation & Preemptive Scheduling**
    *   *Description :* Création de tâches basiques (clignotement, lecture de capteur fictive) et observation de la préemption.
*   **[50 min] IPC Management via Queues**
    *   *Friction attendue :* Compréhension du passage par valeur vs référence dans la **R**andom **A**ccess **M**emory (**RAM**).
    *   *Description :* Implémentation de **I**nter-**P**rocess **C**ommunication (**IPC**) à l'aide de files pour transférer les données entre les tâches.
*   **[50 min] Mutexes & Thread-Safe Drivers**
    *   *Description :* Protection de l'accès au bus I2C par un mutex pour éviter les collisions matérielles entre tâches.
*   **[25 min] Memory Footprint Profiling**
    *   *Description :* Analyse de la taille des piles (stacks) de chaque tâche pour optimiser l'utilisation de la RAM.
*   **[50 min] GPDMA Configuration for Non-Blocking I2C**
    *   *Friction attendue :* Architecture complexe du **G**eneral **P**urpose **D**irect **M**emory **A**ccess (**GPDMA**) sur le STM32U5.
    *   *Description :* Délégation des transferts I2C au GPDMA pour libérer le **C**entral **P**rocessing **U**nit (**CPU**).

## Phase 4 : Intelligence Artificielle & Traitement du Signal (4h35)
*Exploitation des capacités mathématiques.*

*   **[50 min] TFLM Integration & Linker Script Adjustment**
    *   *Friction attendue :* Erreurs de compilation C++ et problèmes d'allocation mémoire avec **T**ensor**F**low **L**ite **M**icro (**TFLM**).
    *   *Description :* Ajout de la bibliothèque TFLM et ajustement du script de l'éditeur de liens.
*   **[50 min] DSP & FPU Activation**
    *   *Description :* Activation de la **F**loating **P**oint **U**nit (**FPU**) et intégration de la bibliothèque **D**igital **S**ignal **P**rocessing (**DSP**).
*   **[50 min] Signal Processing via FFT**
    *   *Friction attendue :* Manipulation des formats de données virgule fixe et flottante.
    *   *Description :* Utilisation d'une **F**ast **F**ourier **T**ransform (**FFT**) pour extraire les fréquences des données du capteur inertiel.
*   **[50 min] Neural Network Inference (8-bit)**
    *   *Description :* Chargement d'un modèle quantifié sur entiers 8 bits et exécution d'une inférence.
*   **[50 min] Inference Latency Profiling**
    *   *Description :* Mesure précise du temps d'exécution à l'aide des compteurs **D**ata **W**atchpoint and **T**race (**DWT**).
*   **[25 min] Final Architecture Review**
    *   *Description :* Vérification de la cohérence de l'architecture complète pour finaliser la description.
