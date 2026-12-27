# FocusBox
### A personal time-management and focus device built using ESP32

---

**Project status:** Working prototype · Under active development

**Technologies:** C++ · ESP32 · Arduino IDE · Embedded Systems

## 01. About My Project

FocusBox is a device I designed and built to help people manage their time, stay focused, and better understand their work habits.

The idea came from a problem I experienced myself. I often struggled to keep track of tasks, remember what I needed to do, and manage my time without becoming overwhelmed. Using my phone for reminders wasn't always helpful; I'd pick it up to check a notification and end up distracted by something else.

I wanted to build something different: a dedicated device that could help me organize my day without introducing more distractions.

What started as a simple task manager gradually developed into a project combining embedded programming, electronics, interface design, and user testing.

## 02. Features

| Feature | Description |
|---|---|
| Task Management | Create tasks and assign start and end times. |
| Saved Task Names | Save frequently used task names for quicker entry. |
| Focus Timer | Run timed focus sessions. |
| Task Reminders | Receive alerts for upcoming tasks. |
| Task Status Tracking | Mark tasks as completed, incomplete, or paused. |
| Progress Tracking | Monitor daily task completion. |
| Task History | Keep a record of task activity. |
| Real-Time Clock | Maintain date and time using a DS3231 module. |
| Touchscreen Interface | Navigate the device through its TFT display. |

## 03. Hardware

The prototype is built around an ESP32-WROOM development board.

| Component | Purpose |
|---|---|
| ESP32-WROOM | Main microcontroller |
| 2.8" ILI9341 TFT | Touchscreen display |
| DS3231 RTC | Real-time clock |
| HC-SR501 PIR Sensor | Motion sensing |
| Buzzer | Audio alerts |
| MicroSD Module | External storage hardware |

## 04. Software and Tools

- **Programming language:** C++
- **Development environment:** Arduino IDE
- **Platform:** ESP32
- **Display libraries:** Adafruit GFX and Adafruit ILI9341
- **Timekeeping:** DS3231 RTC

## 05. Development Process

I began this project without prior experience in C++ or building electronic devices. I had an idea of what I wanted to create, but figuring out how to turn it into something functional was a different challenge.

I learned C++ alongside the development process, gradually working out how to connect the hardware, build the touchscreen interface, manage tasks, and store information.

As the project grew, I encountered problems that couldn't always be solved by adding another feature. Some required revisiting existing code, understanding why something wasn't working, and rebuilding parts of the system while preserving functionality elsewhere.

I also tested the prototype with five people, each using it for four days. Their feedback led to practical changes. For example, I added the ability to save task names after noticing that repeatedly typing the same tasks was becoming unnecessarily tedious.

This process taught me to approach building something as more than getting the first version to work. It meant testing assumptions, identifying problems, listening to users, and being willing to change parts of my original design.

Most importantly, FocusBox changed how I saw my own abilities. I started with an idea and very little technical knowledge. Through learning, experimentation, and plenty of debugging, I discovered that I could actually create something I had once only imagined.

## 06. Future Development

FocusBox is still evolving. My next goals include:

- Designing a custom enclosure to make the device more portable and comfortable to use.
- Improving touchscreen responsiveness.
- Developing weekly and monthly reports to identify task-completion patterns and time-management habits.
- Detecting overlapping tasks and identifying patterns in unfinished work to suggest more realistic schedules.
- Exploring additional sensors and ways for the device to respond to its surroundings.

## 07. Project Status

**Working prototype — under active development.**

FocusBox is an independently developed engineering project. Its hardware and software are being refined through continued testing and iteration.

---

*Designed, programmed, and developed independently.*
