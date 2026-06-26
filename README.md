# Morse Code Transmission and Reception System

## Description
This project is an automated Morse code transmission and reception system, developed on an **ATmega164P** microcontroller. The project was written in **CodeVision AVR** (C language) and allows the input, transmission, reception, and decoding of Morse signals, including a monitoring system for emergency signals.

## Main Features
* **Transmission:** The user can input ASCII characters, which are automatically converted into Morse code using an internal dictionary. The signals are visually displayed through an LED system, respecting international standard timings (Dot = 100ms, Dash = 300ms).
* **Reception and Decoding:** The system takes hardware signals (long/short button presses), samples them using Timer 1 interrupts, and decodes them into letters.
* **SOS Alert:** The system constantly checks the reception buffer. Upon detecting the "SOS" sequence, a 10-second visual alarm is triggered, during which other functionalities are locked for safety reasons.

## Hardware Mapping (Ports)
* **PORT A (In):** Automated state control / FSM (Write, Confirm letter, Delete letter, System reset).
* **PORT B (Out):** LED display for system state (Idle, Edit, Transmit, Receive), Morse signal playback, and SOS alarm.
* **PORT C (In):** Dedicated button for manual input of reception pulses.
* **PORT D (In):** Input of ASCII code for the desired letter and the Start Transmission button.

*Note: The architectural diagrams, Proteus screenshots, and configuration tables inside the documentation PDF are kept in their original Romanian format, but the code, comments, and structural logic are fully translated into English.*