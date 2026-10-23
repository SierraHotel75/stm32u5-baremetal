# Spécification Visuelle d'Architecture : STM32U5 Firmware to AI

Ce document présente l'architecture matérielle et logicielle de l'ensemble du cursus (Phases 1 à 4). Il sert de feuille de route technique pour visualiser comment les composants bare-metal s'articulent jusqu'au déploiement de modèles de **Tiny Machine Learning (TinyML)**.

---

## 1. Vue d'Ensemble Globale : Du Silicium à l'IA

Le système complet forme une chaîne de traitement en temps réel sans blocage du processeur :

```mermaid
flowchart LR
    subgraph S1["PHASE 1 : Matériel & Interruptions"]
        direction TB
        B1["Bouton Utilisateur PC13"] --> EXTI["Contrôleur EXTI13"]
        EXTI --> NVIC["Contrôleur NVIC"]
        NVIC --> ISR["Double ISR Non-Bloquante"]
        T6["Timer Matériel TIM6"] <--> ISR
    end

    subgraph S2["PHASE 2 : Bus & Capteurs"]
        direction TB
        I2C["Contrôleur I2C1 / SPI"] --> IMU["Capteur Inertiel 6-Axes ISM330DHCX"]
        IMU --> DRV["Pilote LL / HAL Personnalisé"]
    end

    subgraph S3["PHASE 3 : RTOS Préemptif"]
        direction TB
        DMA["Contrôleur GPDMA"] --> QUEUE["File de Messages IPC"]
        QUEUE --> T_ACQ["Tâche Acquisition (Haute Priorité)"]
        QUEUE --> T_AI["Tâche Inférence (Basse Priorité)"]
    end

    subgraph S4["PHASE 4 : Traitement & TinyML"]
        direction TB
        DSP["Accélération DSP / FPU"] --> FFT["Prétraitement Signal (FFT)"]
        FFT --> TFLM["Moteur Inférence TensorFlow Lite Micro"]
        TFLM --> CLASS["Classification Gestes / Mouvements (INT8)"]
        CLASS --> DWT["Profilage Latence Registres DWT"]
    end

    S1 ==> S2
    S2 ==> S3
    S3 ==> S4
```

---

## 2. Phase 1 (Bare-Metal & Interruptions) - État : 100% Validé 🎉

Architecture asynchrone actuellement en place dans `main.c` éliminant tout délai bloquant :

```mermaid
sequenceDiagram
    autonumber
    actor Doigt as "Utilisateur"
    participant PC13 as "Broche PC13"
    participant EXTI as "EXTI13"
    participant NVIC as "NVIC ARM"
    participant CPU as "Cœur Cortex-M33"
    participant TIM6 as "Timer TIM6"
    participant LED as "LED Verte PH7"

    Doigt->>PC13: Appui mécanique (Front montant 0V vers 3.3V)
    PC13->>EXTI: Signal brut avec rebonds (5 à 20 ms)
    EXTI->>NVIC: Alerte premier front montant
    NVIC->>CPU: Déclenche EXTI13_IRQHandler()
    activate CPU
    CPU->>LED: Bascule état (ODR ^= OD7)
    CPU->>EXTI: Sourdine bouton (IMR1 &= ~IM13)
    CPU->>TIM6: Lance sablier 50 ms (CR1 |= CEN)
    CPU-->>NVIC: Fin ISR en 1 microseconde
    deactivate CPU

    Note over CPU,TIM6: Le CPU dort via __WFI() pendant que TIM6 compte en tâche de fond

    TIM6->>NVIC: Débordement 50 ms atteint
    NVIC->>CPU: Déclenche TIM6_IRQHandler()
    activate CPU
    CPU->>TIM6: Acquitte alarme (SR = 0)
    CPU->>EXTI: Purge rebonds résiduels (RPR1 = RPIF13)
    CPU->>EXTI: Réactive écoute bouton (IMR1 |= IM13)
    CPU-->>NVIC: Fin ISR en 1 microseconde
    deactivate CPU
```

---

## 3. Phase 2 : Communication & Capteurs (3h45)

Objectif : Concevoir un pilote bas niveau (LL) pour dialoguer avec les capteurs I2C sans bloquer le microcontrôleur.

```mermaid
flowchart TD
    subgraph HW_LAYER["Niveau Matériel (Silicium)"]
        I2C_CLK["Horloge I2C1 (Bus APB1)"]
        PINS["Broches PB8 (SCL) & PB9 (SDA)"]
        PULLUP["Résistances Pull-Up Internes / Externes"]
        PINS --- PULLUP
    end

    subgraph CONFIG_LAYER["Registres de Configuration"]
        TIMINGR["I2C_TIMINGR : Calcul PRESC, SCLL, SCLH pour 100 kHz"]
        CR1["I2C_CR1 : Peripheral Enable (PE)"]
        CR2["I2C_CR2 : Adresse Esclave, NBYTES, START, STOP"]
    end

    subgraph SENSOR["Capteur Embarqué ISM330DHCX"]
        WHO["Registre WHO_AM_I (0x6B) : Vérification communication"]
        ACC["Registres Accéléromètre (OUTX, OUTY, OUTZ)"]
        GYRO["Registres Gyroscope (OUTX, OUTY, OUTZ)"]
    end

    HW_LAYER --> CONFIG_LAYER
    CONFIG_LAYER -->|Trame I2C Start / Addr / Data / Stop| SENSOR
```

---

## 4. Phase 3 : Architecture Concurrente (4h10)

Objectif : Passer d'une boucle simple à un système multitâche préemptif sous **FreeRTOS** avec **Direct Memory Access (GPDMA)**.

```mermaid
flowchart TD
    subgraph HARDWARE["Matériel STM32U5"]
        I2C_BUS["Bus I2C1 (Capteur)"]
        GPDMA1["Canal GPDMA (Transfert autonome vers RAM)"]
        I2C_BUS ==>|Transfert sans CPU| GPDMA1
    end

    subgraph SRAM["Mémoire RAM Interne"]
        BUFFER["Buffer Circulaire DMA"]
        GPDMA1 ==> BUFFER
    end

    subgraph RTOS["Noyau FreeRTOS"]
        QUEUE["File de Messages IPC (Queue)"]
        MUTEX["Mutex d'Accès Matériel (Bus I2C)"]

        TASK1["Tâche 1 : Acquisition Capteur (Haute Priorité)<br/>Fréquence : 100 Hz<br/>Rôle : Emballe les échantillons"]
        TASK2["Tâche 2 : Surveillance & Bouton (Moyenne Priorité)<br/>Rôle : Gestion états système"]
        TASK3["Tâche 3 : TinyML Inférence (Basse Priorité)<br/>Rôle : Calcul lourd sur fenêtre glissante"]

        BUFFER --> TASK1
        TASK1 -->|Envoi pointeur échantillon| QUEUE
        QUEUE -->|Réception données prêtes| TASK3
        TASK1 -.->|Protégé par| MUTEX
    end
```

---

## 5. Phase 4 : TinyML & Traitement du Signal (4h35)

Objectif : Intégrer un modèle de réseau de neurones quantifié pour classifier les mouvements du capteur en local sur le microcontrôleur.

```mermaid
flowchart LR
    subgraph INPUT["1. Données Brutes"]
        RAW["Données IMU 6-Axes (Accél. X, Y, Z + Gyro X, Y, Z)<br/>Fenêtre glissante 128 points (1.28 s)"]
    end

    subgraph DSP_PIPE["2. Prétraitement DSP"]
        FPU["Unité Virgule Flottante (FPU Cortex-M33)"]
        FFT["Transformée de Fourier Rapide (CMSIS-DSP FFT)"]
        FEAT["Extraction Caractéristiques : Fréquences & Énergie"]
        FPU --- FFT --> FEAT
    end

    subgraph TFLM_ENGINE["3. Moteur TinyML"]
        MODEL["Modèle Quantifié INT8 (Poids 8 bits dans Flash)"]
        ARENA["Tensor Arena (Buffer mémoire statique en RAM)"]
        INTERP["Interpréteur TensorFlow Lite Micro"]
        MODEL & ARENA --> INTERP
    end

    subgraph OUTPUT["4. Sortie & Métrologie"]
        PRED["Prédiction : Marche, Repos, Geste spécifique"]
        LATENCY["Mesure Latence exacte (Cycles DWT / Microsecondes)"]
    end

    INPUT ==> DSP_PIPE
    DSP_PIPE ==> TFLM_ENGINE
    TFLM_ENGINE ==> OUTPUT
```

---

## 6. Synthèse des Livrables CV

| Phase | Compétence Clé Démontrée | Mot-clé Technique CV |
| :--- | :--- | :--- |
| **Phase 1** | Registres bare-metal, interruptions vectorisées sans blocage | CMSIS, NVIC, EXTI, Timers bare-metal, Debounce asynchrone |
| **Phase 2** | Écriture de protocoles de communication matérielle | I2C, SPI, Driver Low-Layer, Analyseur logique, IMU |
| **Phase 3** | Système d'exploitation temps-réel préemptif | FreeRTOS, IPC Queues, Mutexes, GPDMA, Memory Profiling |
| **Phase 4** | Intelligence artificielle embarquée sous contraintes | TinyML, TensorFlow Lite Micro, CMSIS-DSP, FFT, INT8, DWT |
