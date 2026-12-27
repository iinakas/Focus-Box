# FocusBox
### A personal time-management and focus device built using ESP32

---

**Project status:** Working prototype · Under active development

**Technologies:** C++ · ESP32 · Arduino IDE · Embedded Systems

---

## 01. About My Project

FocusBox is a device I designed and built to help people manage their time, stay focused, and better understand their work habits.

The idea came from a problem I experienced myself. I often struggled to keep track of tasks, remember what I needed to do, and manage my time without becoming overwhelmed. Using my phone for reminders wasn't always helpful; I'd pick it up to check a notification and end up distracted by something else.

I wanted to build something different: a dedicated device that could help me organize my day without introducing more distractions.

What started as a simple task manager gradually developed into a project combining embedded programming, electronics, interface design, and user testing.

---

## 02. Features

| Feature | Description |
|:---|:---|
| **Task Management** | Create tasks and assign start and end times. |
| **Saved Task Names** | Save frequently used task names for quicker entry. |
| **Focus Timer** | Run timed focus sessions. |
| **Task Reminders** | Receive buzzer alerts for upcoming tasks. |
| **Presence Detection** | Detect motion around the desk using a PIR sensor. |
| **Task Status Tracking** | Mark tasks as completed, incomplete, or paused. |
| **Progress Tracking** | Monitor daily task completion. |
| **Task History** | Keep a record of task activity on a MicroSD card. |
| **Real-Time Clock** | Maintain date and time using a DS3231 module. |
| **Touchscreen Interface** | Navigate the device through its 2.8" TFT display.



<img width="880" height="560" alt="WhatsApp Image 2026-12-24 at 11 07 15 PM" src="https://github.com/user-attachments/assets/90387a61-8597-4586-8d41-93536ee97029" />



---

## 03. Hardware

The prototype is built around an ESP32-WROOM development board.

| Component | Connection | Purpose |
|:---|:---:|:---|
| ESP32-WROOM | — | Main microcontroller |
| 2.8" ILI9341 TFT | SPI | Touchscreen display |
| DS3231 RTC | I2C | Real-time clock |
| HC-SR501 PIR Sensor | GPIO | Motion sensing |
| Buzzer | GPIO | Audio alerts |
| MicroSD Module | SPI | External storage for task history |



<img width="880" height="560" alt="WhatsApp Image 2026-12-24 at 11 09 53 PM" src="https://github.com/user-attachments/assets/b7c38027-5860-4e02-998b-d14baec1f323" />


---

## 04. Software and Tools

- **Programming language:** C++
- **Development environment:** Arduino IDE
- **Platform:** ESP32
- **Display & touch libraries:** Adafruit GFX, Adafruit ILI9341, XPT2046_Touchscreen
- **Timekeeping & storage:** RTClib, SD, SPI, Wire

---

## 05. Development Process

I began this project without prior experience in C++ or building electronic devices. I had an idea of what I wanted to create, but figuring out how to turn it into something functional was a different challenge.

I learned C++ alongside the development process, gradually working out how to connect the hardware, build the touchscreen interface, manage tasks, and store information.

As the project grew, I ran into problems that couldn't be solved just by adding another feature. For example, the touchscreen looked aligned on screen, but tapping a button often registered somewhere completely different—forcing me to map the raw touch coordinates to the actual screen pixels instead of guessing at the UI layout. Other problems meant going back into older code, understanding why something was breaking, and rebuilding parts of the system without losing what already worked.

I also tested the prototype with five people, each using it for four days. Their feedback led to practical changes. For example, I added the ability to save task names after noticing that repeatedly typing the same tasks was becoming unnecessarily tedious.

This process taught me to approach building something as more than getting the first version to work. It meant testing assumptions, identifying problems, listening to users, and being willing to change parts of my original design.

Most importantly, FocusBox changed how I saw my own abilities. I started with an idea and very little technical knowledge. Through learning, experimentation, and plenty of debugging, I discovered that I could actually create something I had once only imagined.

---

## 06. Future Development

FocusBox is still evolving. My next goals include:

- Designing and 3D-printing a custom enclosure to make the device more portable and comfortable to use.



















- Improving touchscreen responsiveness.
- Developing weekly and monthly reports to identify task-completion patterns and time-management habits.
- Detecting overlapping tasks and identifying patterns in unfinished work to suggest more realistic schedules.
- Exploring additional sensors and ways for the device to respond to its surroundings.

---

*Designed, programmed, and developed independently.*
