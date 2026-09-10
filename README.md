https://youtu.be/yQum5iMmtxE?list=LL you can check out the demonstration video here


Welcome to **simon says Memory Game**! This is a classic retro simon-says/memory game built entirely in bare-metal C for the **STM32F103** microcontroller. Watch cute  face react on the OLED screen as you try to match his musical sequences! 

---

## ✨ Features

* **🎛️ Animated :** cute sleepy face , sings along with the notes, concentrates hard during your turn, and gets deeply sad if you lose!
* **🎵 Iconic Soundtracks:** Starts with a custom **Super Mario Intro** melody to kick off the party!
* **👾 Progressive Difficulty:** The further you go, the longer the melody sequence gets, and the faster cute face sings!
* **🎉 Party Mode:** Flashes all LEDs and plays a happy celebration track when you perfectly clear a level.
* **😢 Heartbreaking Defeat:** Plays a slow, dramatic sadness song when you hit the wrong button.
* **🏆 High Score Tracker:** Tracks your highest level right on the screen.

---

## 🛠️ Hardware Setup

To play this game, connect your STM32 to the following components:

| Component | Pin Configuration | Description |
| :--- | :--- | :--- |
| **⚪ White LED** | `PB0` | Note C5 |
| **🟢 Green LED** | `PB1` | Note E5 |
| **🟡 Yellow LED** | `PB10` | Note G5 |
| **🔴 Red LED** | `PB11` | Note C6 |
| **🔊 Active Buzzer** | `PB8` | Plays all game melodies & button tones |
| **📟 OLED Display** | `PB6` (SCL), `PB7` (SDA) | Bit-bang I2C connection for  the face |
| **🔘 Buttons (x4)** | `PA0` to `PA3` | Internal Pull-up inputs for player controls |

---

## 🎮 How to Play

1. **Press the Start Button** (`PA0`) to wake the cute face up and listen to the Mario intro theme!
2. **Watch & Listen:** the cute face  will sing a sequence of notes and light up the matching LEDs.
3. **Copy the cute face:** Press the buttons to copy the exact same melody. Every button press gives instant audio and visual feedback!
4. **Win or Reset:** Get it right, and it's **Party Time**! Get it wrong, and the cute face cries while resetting your current level. Try to beat your High Score! 🚀

---

## 💻 Technical Details

This project is written in **pure, bare-metal C** without any HAL or Standard Peripheral Libraries. 
* Uses direct register access for GPIO and RCC configuration.
* Implements precise bit-banged I2C for SSD1306 OLED screen rendering.
* Uses custom frequency cycle loops for software-driven PWM audio generation.

*Made with 💖 for embedded systems learning.*
