# 🍳 OLD Induction Control Panel - Reverse Engineering

## 📝 Overview
This repository contains the firmware and reverse-engineering documentation for an old induction cooktop control panel. The goal of this project is to understand the proprietary hardware design, map out the control signals, and write custom firmware to bring the control board back to life using an STM32 microcontroller.

This project is perfect for anyone interested in hardware hacking, embedded systems, and repurposing old appliance electronics!

## 🛠️ Toolchain & Environment
The firmware for this project was generated and developed using the standard STM32 ecosystem:
*   **Microcontroller:** STM32 (ARM Cortex-M core)
*   **Hardware Configuration:** [STM32CubeMX](https://www.st.com/en/development-tools/stm32cubemx.html) (Used for pinout routing, clock configuration, and peripheral setup)
*   **IDE / Compiler:** [Keil MDK-ARM](https://www.keil.com/) (µVision)
*   **Language:** C

## 📂 Repository Structure
*   `Core/` - Contains the main application source code (`main.c`, interrupts, etc.).
*   `Drivers/` - STM32 HAL (Hardware Abstraction Layer) drivers and CMSIS files.
*   `MDK-ARM/` - Keil µVision project workspace and settings.
*   `*.ioc` - The STM32CubeMX configuration file. 
*   *(Note: Build artifacts and `.o`/`.crf` files are ignored via `.gitignore` to keep the repo clean).*

## 🚧 Work in Progress (Coming Soon)
Reverse engineering hardware is an ongoing process! The following documentation will be added to this repository soon:
- [ ] **Pinout Connections:** Detailed mapping between the STM32 and the induction panel's user interface (buttons, LEDs, displays).
- [ ] **Hardware Diagrams:** Block diagrams showing how the power delivery and control logic are separated.
- [ ] **Schematics:** Traced reverse-engineered schematics of the control board.
- [ ] **Communication Protocol:** Documentation on how the control board talks to the main induction coil driver board (if applicable).

## 🚀 How to Use / Build
1. Clone this repository to your local machine:
   ```bash
   git clone [https://github.com/AbhishekSinghRajput2002/OLD-Induction-ControlPanel-Reverse-Engineering.git](https://github.com/AbhishekSinghRajput2002/OLD-Induction-ControlPanel-Reverse-Engineering.git)