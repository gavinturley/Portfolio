# Design Journey

*How my skills and understanding developed as an electronic circuit designer.*
---

## 1. Timeline: the classes that built my skills, in the order I took them

| Order | Term | School | Course | What it gave me | Where it shows up |
|-------|------|--------|--------|-----------------|-------------------|
| 1 | Fall 2024 | BYU-Idaho | **ECEN 101 Intro to ECEN**; **PH 121 Physics I**; **MATH 112 Calculus I**; **CSE 110 Intro to Programming** | First exposure to electrical engineering, physics, and programming | Background |
| 2 | Winter 2025 | BYU-Idaho | **ECEN 150 Circuit Analysis I**; **ECEN 240 Digital Systems**; CSE 121C C Language; MATH 113 Calculus II | Circuit analysis basics, digital logic, C | Background for Artifacts 1–4 |
| 3 | Spring 2025 | BYU-Idaho | **ECEN 250 Circuit Analysis II**; **ECEN 260 Microprocessor-Based Systems**; **ECEN 299 Circuit Fab/Eval Lab**; MATH 215 Multivariable Calculus | [WHAT YOU DID: e.g. first microcontroller work, building and testing circuits] | Sound-reactive camera system (summer 2025) *[confirm link]* |
| 4 | Fall 2025 | BYU | EC EN 192 Freshman Project; PHSCS 220 Electricity & Magnetism; MATH 213 Linear Algebra | [ ] | [ ] |
| 5 | Winter 2026 | BYU | EC EN 224 Intro to Computer Systems; EC EN 225 Computer Systems Lab; MATH 334 Differential Equations; CS 235 Data Structures | [E.G. low-level systems, ODEs behind RC and filter behavior] | [ ] |
| 6 | Summer 2026 | BYU | CS 240 Advanced Software Construction | Large software projects, testing | Chess server (side project) |
| 7 | **Fall 2026** | BYU | **EC EN 340 Electronic Circuit Design 1**; EC EN 380 Signals & Systems; EC EN 330 Intro to Embedded Programming | Designing analog circuits to a spec: SPICE, filters, KiCad PCB | **Artifacts 1–4** |

---

## 2. Past Projects

**Connect 4 Bot:** I programmed a bot that would check every possible move up to a certain depth in Connect 4 and return the best possible move. I started out with a function that would grade the board and try every possible move, finding the best moves for the computer that would minimize the best moves for the human (minimax). Then I added on Alpha-Beta pruning which would stop searching on paths that neither player would possibly let happen, reducing the calculation time by about half. I then added Zobrist hashing, which let me save board layouts in a hash set so I could pull scores from there instead of recalculating every time. All of these strategies were new to me so I watched YouTube videos and asked AI questions in order to understand these concepts more fully. The final product is found in this repo.

---

## 3. Extracurricular Work

**CA Engineering:** Outside of class, I am an Engineer in Training (EIT) at CA Engineering in Draper, Utah. In this role, I work side by side with senior engineers to write firmware, run tests, design PCBs, and match antennas for various large companies. I am currently the main tester for software that connects devices we are doing tests on to our backend databases, which has made me well versed in software testing procedures and bug finding. Another major project I have been a part of was the designing and coding a program that would take a picture of a PCB, find a QR code, crop the image said code, and use Optical Character Recognition (OCR) to match the QR code to the text on a label, resulting in less errors when shipping products out.

**BYU Racing:** I am also currently a member of the Electronics Subteam of the BYU Racing Club where I lead a group of other students to program the Electronic Control Unit (ECU) for our Formula FSAE car. In this role I have learned leadership and mentorship as well as the ability to plan around and meet deadlines. This role has also taught me how to deal with strict timing, safety checks, and fast calculations to make the car drive as smooth and as safely as possible.

Along with that role, I am a part of the team designing the hardware for our Battery Management System (BMS). In this role, we have to deal with the integration of the high voltage and low voltage parts of the car using ISO SPI communication, battery cell temperature and voltage checks, and component selection to make sure the boards work as intended and safely.


---

## 4. Where I'm headed

My next goals are to continue to widen my understanding of engineering principles and become a more important part of my lab groups, internship, and racing team. Along with that, I have a couple of personal projects I want to dive deeper into:

**Self-balancing Pendulum:** I am currently working on programming an STM32 microcontroller to use a stepper motor to balance a pendulum. For the hardware side of things, I am going to use a rotary encoder to determine the angle of the pendulum as well as design a PCB that will hold the other components I need to give accurate readings quickly. As for software, I want to start of with tuning a PID to balance it and then see where I can go from there.

**AI Chess Bot:** To build off of the work I've done on the Connect 4 bot, I want to program an AI chess bot that will calculate the best moves far in advance. My minimax algorithm is good but can only calculate up to 8 moves in advance without taking a significant amount of time to come up with the best position. I want to learn about and understand better ways of calculating moves as well as do a deep dive into neural networks to do the calculations.

---