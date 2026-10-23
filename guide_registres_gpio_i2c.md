# Guide des Registres Matériels : GPIO & I2C

Ce document sert de référence technique pour comprendre le rôle physique et la manipulation registre par registre de chaque bloc matériel utilisé dans la Phase 2.

---

## 1. Zoom sur le registre PUPDR (Pull-Up / Pull-Down Register)

### Qu'est-ce que c'est physiquement ?
À l'intérieur de la puce STM32, directement derrière chaque broche physique, les ingénieurs de ST ont gravé **deux résistances miniatures intégrées** (d'environ 40 kΩ chacune) :
1. Une résistance reliée au rail d'alimentation **+3.3V** (Pull-Up).
2. Une résistance reliée à la masse **0V / GND** (Pull-Down).

Chacune de ces deux résistances est commandée par un interrupteur électronique miniature :

```text
                  +3.3V (Alimentation)
                    │
             ┌──────┴──────┐
             │ Interrupteur│  Commandé par PUPDR = 01 (Pull-Up)
             └──────┬──────┘
                    │
               [ 40 kΩ ]      Résistance de tirage interne vers le HAUT
                    │
    BROCHE ─────────┴─────────> VERS L'EXTÉRIEUR / BUS I2C
                    │
               [ 40 kΩ ]      Résistance de tirage interne vers le BAS
                    │
             ┌──────┴──────┐
             │ Interrupteur│  Commandé par PUPDR = 10 (Pull-Down)
             └──────┬──────┘
                    │
                   GND (0V)
```

### Pourquoi a-t-on besoin de PUPDR en I2C ?
* Dans l'étape précédente, nous avons configuré les broches en **Drain Ouvert** (`OTYPER = 1`).
* En Drain Ouvert, la broche ne sait que tirer le fil à 0V. Elle est incapable d'envoyer du 3.3V.
* Il faut donc obligatoirement un "élastique" (la résistance Pull-Up) pour remonter le fil à 3.3V quand personne ne parle.
* Si la carte électronique ne possède pas de résistances physiques soudées sur ces broches externes, **activer le Pull-Up interne du MCU via PUPDR sauve la communication**.

### Encodage binaire dans PUPDR (2 bits par broche) :
| Valeur binaire | Mode | Comportement électrique |
| :--- | :--- | :--- |
| **`00`** | Flottant (*No Pull*) | Les deux interrupteurs sont ouverts. Aucune résistance active. |
| **`01`** | **Pull-Up** | L'interrupteur du haut se ferme : la broche est tirée doucement vers +3.3V. |
| **`10`** | Pull-Down | L'interrupteur du bas se ferme : la broche est tirée doucement vers 0V. |
| **`11`** | Réservé | Non utilisé. |

---

## 2. Récapitulatif des 5 Registres GPIO pour un Bus de Communication

Pour transformer une broche brute en ligne de communication I2C, 5 registres interviennent dans cet ordre précis :

| Registre | Rôle matériel | Valeur pour I2C (PB8 / PB9) |
| :--- | :--- | :--- |
| **1. RCC->AHB2ENR1** | Allume l'horloge du port dans le silicium | `RCC_AHB2ENR1_GPIOBEN` |
| **2. GPIOx->MODER** | Choisit le mode général de la broche | `10` = Fonction Alternée |
| **3. GPIOx->AFR** | Choisit le périphérique interne à connecter | `AF4` = Contrôleur I2C1 |
| **4. GPIOx->OTYPER** | Choisit l'étage de sortie électrique | `1` = Drain Ouvert (*Open-Drain*) |
| **5. GPIOx->PUPDR** | Active la résistance de rappel interne | `01` = Résistance de tirage vers 3.3V (*Pull-Up*) |

---

## 3. Les Registres du Contrôleur I2C (À venir)

Une fois les broches physiquement prêtes, le contrôleur I2C1 est configuré par ses propres registres :

1. **`I2C1->TIMINGR`** (Timing Register) :
   * Règle la vitesse d'horloge du bus (100 kHz).
   * Découpe chaque cycle en temps de niveau haut (`SCLH`), niveau bas (`SCLL`), temps de montée et de descente.
2. **`I2C1->CR1`** (Control Register 1) :
   * Contient le bit `PE` (Peripheral Enable) pour allumer le moteur I2C.
3. **`I2C1->CR2`** (Control Register 2) :
   * Utilisé lors d'un échange pour indiquer l'adresse du capteur esclave, le nombre d'octets à transférer (`NBYTES`) et déclencher le signal `START` ou `STOP`.
4. **`I2C1->ISR`** (Interrupt and Status Register) :
   * Indique l'état matériel du bus : buffer d'émission vide (`TXIS`), octet reçu prêt (`RXNE`), accusé de réception reçu (`NACKF`), transfert terminé (`TC`).
