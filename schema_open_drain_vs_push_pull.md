# Représentation Graphique : Push-Pull vs Open-Drain (I2C)

![Schéma Électrique Push-Pull vs Open-Drain](schema_open_drain.jpg)

![Trajet du Courant Électrique dans le bus I2C](schema_courant_i2c.jpg)

![Transmission d'un Bit 1 vs Transmission d'un Bit 0](schema_i2c_bit0_vs_bit1.jpg)

Ce document illustre la différence électrique interne entre le mode **Push-Pull** (utilisé pour les LED) et le mode **Open-Drain + Pull-Up** (obligatoire pour le bus I2C).

---

## 1. Schéma Électrique Comparatif (Vue Transistors)

```text
       MODE PUSH-PULL (Interdit en I2C)                    MODE OPEN-DRAIN + PULL-UP (Standard I2C)

              +3.3V (Alimentation)                                   +3.3V (Alimentation)
                │                                                      │
         ┌──────┴──────┐                                        ┌──────┴──────┐
         │ Interrupteur│                                        │  Résistance │ (Résistance de tirage /
         │   du HAUT   │ (Transistor P-MOS)                     │   Pull-Up   │  "L'élastique")
         │  (Push 3.3V)│                                        └──────┬──────┘
         └──────┬──────┘                                               │
                ├────────────> BROCHE PHYSIQUE                         ├────────────> LIGNE PARTAGÉE (SDA / SCL)
         ┌──────┴──────┐                                        ┌──────┴──────┐
         │ Interrupteur│                                        │ Interrupteur│
         │   du BAS    │ (Transistor N-MOS)                     │   du BAS    │ (Unique transistor N-MOS)
         │  (Pull GND) │                                        │  (Tire à 0V)│
         └──────┬──────┘                                        └──────┬──────┘
                │                                                      │
               GND (Masse 0V)                                         GND (Masse 0V)
```

---

## 2. Le Danger en Push-Pull (Pourquoi deux composants s'affrontent)

Si le Microcontrôleur (MCU) et le Capteur sont tous les deux en Push-Pull sur le même fil :

```mermaid
flowchart LR
    subgraph MCU["Microcontrôleur (Veut envoyer un '1')"]
        VCC1["+3.3V"] --> SW_TOP["Interrupteur Haut FERMÉ"]
    end

    subgraph WIRE["Ligne physique partagée"]
        LINE["FIL SDA"]
    end

    subgraph SENSOR["Capteur (Veut envoyer un '0')"]
        SW_BOT["Interrupteur Bas FERMÉ"] --> GND1["GND (0V)"]
    end

    SW_TOP ==>|3.3V| LINE
    LINE ==>|Court-circuit direct : Courant destructeur !| SW_BOT
```

---

## 3. La Solution Open-Drain + Pull-Up (Sécurité totale sur bus partagé)

Sur le bus I2C, personne ne pousse de 3.3V. La ligne monte toute seule grâce à la résistance :

```mermaid
flowchart TD
    VCC["Alimentation +3.3V"] --> R_PULLUP["Résistance Pull-Up (4.7 kΩ)"]
    R_PULLUP --> BUS_LINE["LIGNE PARTAGÉE (SDA / SCL)"]

    subgraph MCU["Microcontrôleur"]
        SW_MCU["Interrupteur Bas (N-MOS)"] --> GND_MCU["GND (0V)"]
    end

    subgraph SENSOR1["Capteur Accéléromètre"]
        SW_S1["Interrupteur Bas (N-MOS)"] --> GND_S1["GND (0V)"]
    end

    subgraph SENSOR2["Capteur Pression"]
        SW_S2["Interrupteur Bas (N-MOS)"] --> GND_S2["GND (0V)"]
    end

    BUS_LINE --- SW_MCU
    BUS_LINE --- SW_S1
    BUS_LINE --- SW_S2
```

### Table de fonctionnement sur le fil :
| État des composants | État du fil électrique | Niveau logique résultant |
| :--- | :--- | :--- |
| **Tout le monde lâche le fil (interrupteurs ouverts)** | La résistance Pull-Up ramène doucement la ligne au 3.3V | **Niveau '1' (Repos)** |
| **Un composant ferme son interrupteur vers GND** | Le composant draine le courant vers 0V | **Niveau '0' (Donnée active)** |
| **Deux composants ferment leur interrupteur en même temps** | Les deux drainent vers 0V sans aucun conflit électrique | **Niveau '0' (Pas de court-circuit)** |
