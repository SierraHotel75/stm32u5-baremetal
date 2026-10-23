# Guide de Configuration Temporelle I2C : Le Registre I2C_TIMINGR

## 1. Pourquoi un simple compteur ne suffit pas en I2C ?

Sur un timer classique (ex: `TIM6->ARR = 49` ou `SysTick->LOAD = 3999`), une seule valeur définit la période globale.
En protocole **I2C**, les contraintes électriques et le protocole imposent de respecter simultanément plusieurs paramètres temporels critiques :

```
SCL :   ___/‾‾‾‾‾‾‾‾\____________/‾‾‾‾‾‾‾‾\___
           |<-SCLH->|<---SCLL--->|
SDA :   XXXX[   Donnée stable   ]XXXXXXXXXXXXX
            |<-SCLDEL->|<-SDADEL->|
```

1. **Temps de montée physique ($t_r$)** : Comme les lignes sont en Open-Drain, le passage de 0V à 3.3V dépend des résistances de Pull-Up et des capacités parasites (ce n'est pas un front instantané).
2. **Temps de préparation ($t_{SU;DAT}$ / SCLDEL)** : La donnée sur SDA doit être stable **avant** le front montant de SCL pour que le récepteur puisse l'échantillonner sans gigue.
3. **Temps de maintien ($t_{HD;DAT}$ / SDADEL)** : La donnée sur SDA doit rester stable **après** le front descendant de SCL pour éviter toute confusion avec une condition de START ou STOP.

---

## 2. Décomposition du Registre 32 bits I2C_TIMINGR

Le registre `I2C_TIMINGR` du STM32U5 découpe la configuration en 5 champs indépendants :

| Bits | Champ | Description | Formule temporelle |
| :--- | :--- | :--- | :--- |
| **31:28** | `PRESC[3:0]` | Prescaler d'horloge I2C | $t_{PRESC} = (PRESC + 1) \times t_{I2CCLK}$ |
| **23:20** | `SCLDEL[3:0]` | Délai de configuration des données (*Setup Time*) | $t_{SCLDEL} = (SCLDEL + 1) \times t_{PRESC}$ |
| **19:16** | `SDADEL[3:0]` | Délai de maintien des données (*Hold Time*) | $t_{SDADEL} = SDADEL \times t_{PRESC}$ |
| **15:8** | `SCLH[7:0]` | Durée de l'état haut de SCL (*High Period*) | $t_{SCLH} = (SCLH + 1) \times t_{PRESC}$ |
| **7:0** | `SCLL[7:0]` | Durée de l'état bas de SCL (*Low Period*) | $t_{SCLL} = (SCLL + 1) \times t_{PRESC}$ |

---

## 3. Calcul pour une horloge de 4 MHz en Mode Standard (100 kHz)

* Horloge périphérique I2C1 : $f_{I2CCLK} = 4\text{ MHz} \implies t_{I2CCLK} = 250\text{ ns}$.
* Fréquence cible : $100\text{ kHz} \implies \text{Période } T_{SCL} = 10\text{ µs} = 10\,000\text{ ns}$.

### Valeurs optimales (conformes RM0456 Table 663) :
1. **`PRESC = 0x0`** : $t_{PRESC} = (0 + 1) \times 250\text{ ns} = 250\text{ ns}$.
2. **`SCLL = 0x13` (19)** : $t_{SCLL} = (19 + 1) \times 250\text{ ns} = 5.0\text{ µs}$ (respecte la norme $\ge 4.7\text{ µs}$).
3. **`SCLH = 0x0F` (15)** : $t_{SCLH} = (15 + 1) \times 250\text{ ns} = 4.0\text{ µs}$ (respecte la norme $\ge 4.0\text{ µs}$).
4. **`SDADEL = 0x2` (2)** : $t_{SDADEL} = 2 \times 250\text{ ns} = 500\text{ ns}$.
5. **`SCLDEL = 0x4` (4)** : $t_{SCLDEL} = (4 + 1) \times 250\text{ ns} = 1250\text{ ns}$.

En tenant compte du délai matériel interne de détection des fronts ($t_{SYNC1} + t_{SYNC2} \approx 1.0\text{ µs}$) :
$$t_{SCL} = 5.0\text{ µs} + 4.0\text{ µs} + 1.0\text{ µs} = 10.0\text{ µs} \implies f_{SCL} = 100\text{ kHz}$$

### Assemblage de la valeur 32 bits :
```
  PRESC      SCLDEL     SDADEL       SCLH         SCLL
[31:28]    [23:20]    [19:16]      [15:8]        [7:0]
  0x0        0x4        0x2         0x0F         0x13
```
Valeur hexadécimale complète : **`0x00420F13`**.
