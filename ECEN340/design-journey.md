# ECEn 340 Digital Portfolio: A Design Journey
 
Fall 2026 · Electronics Design Portfolio
 
## Overview
 
This portfolio follows my growth across ECEn 340, from installing a simulator and plotting my first voltage divider to designing, building, and debugging a working laser tag receiver on a PCB. Each artifact is presented the same way: **Goal** (what I was trying to do), **Learning** (what I took from it), **Revisions / Verification** (how I improved and checked it), and **Growth** (how it changed the way I work).
 
The thread through the semester: **simulate first, add non-idealities, verify against specifications, then confirm in hardware.** Each project made that habit stronger.
 
| # | Artifact | Type | Focus |
|---|---|---|---|
| 1 | Lab 1: Circuit Simulation | Lab / SPICE | ngspice, Qucs-S, DC/AC/transient, equations, sweeps, netlists |
| 2 | Lab 2: Basic Op Amp Amplifier | Lab / SPICE + hardware | GBW, current limit, headroom, bandpass filter |
| 3 | Project 2: Light-Following Robot | Design project | Single op amp, DC rejection, single supply |
| 4 | Project 3: Heart Rate Monitor | Design project | Differential noise cancellation, resistor-only design |
| 5 | Project 4: Common-Source Amplifier | Design project | MOSFET biasing, active regime, gain maximization |
| 6 | Project 5: Headphone Driver (Common Drain) | Design project | Power delivery, robustness to load and frequency |
| 7 | Laser Tag Board | Capstone lab | Receiver and transmitter: SPICE, breadboard, PCB |
 
---
 
## 1. Lab 1: Circuit Simulation
 
**Artifact:** Simulated circuits in Qucs-S/ngspice (DC table, transient plot, AC sweep, dB equations, capacitor parameter sweep) and two Gradescope netlists: a 1 kHz passive low-pass filter and a gain of -10 inverting amplifier with the MCP6002.
 
### Goal
Learn the tools I would use all semester: install ngspice and Qucs-S, then use them to predict and check circuit behavior. The circuit was a simple RC filter driven by Vin = 3 + 1·sin(2π·1000t), simulated in DC, transient, and AC modes.
 
### Learning
- **The three analyses answer different questions.** DC gives the operating point, transient shows time behavior (including settling), and AC shows frequency response using phasors.
- **Phasors in practice.** AC results are complex numbers, so peak-to-peak comes from converting to polar form and doubling the magnitude.
- **Decibels and log scales.** Plotting gain in dB against log frequency made the -3 dB corner easy to find, and writing an equation to compute it was more reliable than placing a marker by eye.
- **Steady state is not instant.** The transient plot takes several cycles to settle, so peak-to-peak must be measured after settling, either by moving the start time or by masking the vector.
- **Netlists are the real design record.** The GUI draws the circuit, but the text netlist is what actually gets simulated and graded.
 
### Revisions / Verification
I checked simulated values against hand calculations: the DC output against a voltage divider, and the corner frequency against 1/(2πRC). I then used a parameter sweep to tune the capacitor until the corner landed at 1 kHz, and replaced marker-hunting with an equation.
 
### Growth
I started the semester treating the simulator as a calculator that confirms an answer. By the end of this lab I was treating it as an experimental bench, where I could sweep a parameter, measure with equations, and export a clean, reproducible netlist.
 
---
 
## 2. Lab 2: Basic Op Amp Amplifier
 
**Artifact:** Inverting amplifier (gain -10) on a split 4 V supply, simulation of non-idealities (GBW, output short-circuit current, headroom), breadboard measurements, and a bandpass filter (100 Hz to 10 kHz, mid-band gain 10) using a single MCP6002.
 
### Goal
Move from ideal op amps to real ones: understand what limits an MCP6002 and then design an amplifier that works within those limits. This included creating ±2 V rails from a single 4 V battery with a resistor divider and bypass capacitors.
 
### Learning
- **Gain trades against bandwidth.** Sweeping closed-loop gain from 10 to 100 showed the bandwidth shrinking while the gain-bandwidth product stayed roughly constant.
- **Real outputs have limits.** The op amp sources and sinks different maximum currents, and the output cannot reach the rails, so headroom is lost at both the top and bottom.
- **Power supply design is part of the circuit.** The divider only creates a clean ground reference if its current is much larger (about 10×) than the current drawn through the ground connection, and the capacitors keep the rails steady.
- **Measurement technique matters.** The oscilloscope ground is tied to the function generator ground, so measuring across floating nodes requires two probes and a math subtraction, otherwise the circuit is accidentally shorted.
 
### Revisions / Verification
I verified in two ways: simulation (plots of gain versus frequency, short-circuit current, and clipping) and a breadboard build where I measured gain at about 1 kHz, the rail, and the gain-bandwidth product, then compared the numbers. I confirmed the supply was solid by checking that vp and vn were DC and not varying. The bandpass design was verified against its specifications (corners at 100 Hz and 10 kHz, gain of 10 at 1 kHz) before submitting to Gradescope.
 
### Growth
This lab taught me to ask "what will limit this design?" before building. Every later project began with the op amp's limits (supply, current, headroom, bandwidth) as design constraints and not as surprises discovered at the end.
 
---
 
## 3. Project 2: Light-Following Robot
 
**Artifact:** NGspice netlist (`.cir`) with an MCP6002 amplifier powered by a 9 V battery.
 
### Goal
A light-following robot must ignore room light and respond only to a flashlight modulated sinusoidally. The input was a 0.1 mA peak-to-peak AC current through a 1000 Ω resistor. The target was a **1 V ±5% peak-to-peak output with an average output below 1 mV**, using only a 9 V battery and without breaking any existing connections.
 
### Learning
- **The ambient light is a DC offset, and the useful signal is AC.** The design has to amplify one and reject the other.
- **A single battery means no negative rail.** I had to create a reference level so the output could swing in both directions without clipping, while still ending up with an average output below 1 mV.
- **Specification arithmetic comes first.** The 0.1 mA through 1 kΩ gives 0.1 V peak-to-peak, so the required gain is about 10 V/V, which set my starting point.
 
### Revisions / Verification
I verified the peak-to-peak output with a transient simulation after steady state, and checked the average output separately, since the two specs can conflict. Gradescope confirmed the final netlist met the requirements.
 
### Growth
This was my first full design under multiple simultaneous constraints. I learned to write down every specification as a number, then check each one individually and not trust that meeting one means meeting all.
 
---
 
## 4. Project 3: Heart Rate Monitor (Photoplethysmography)
 
**Artifact:** Differential amplifier netlist using an MCP6002, resistors only, two +15 V supplies, and three current sources modeling two sensors.
 
### Goal
A wearable heart rate sensor must separate the pulse signal (1.5 Hz, 90 beats per minute) from motion artifact (3 Hz). Sensor 1 sees both pulse and motion (1 µA at 1.5 Hz plus 5 µA at 3 Hz). Sensor 2 sees only motion (10 µA at 3 Hz). The output needed **2 Vpp at 1.5 Hz and under 0.02 Vpp at 3 Hz**, with no capacitors allowed.
 
### Learning
- **Noise cancellation by subtraction.** Because both sensors see the motion, a difference amplifier can cancel it while keeping the pulse. The catch is that the motion amplitudes differ (5 µA versus 10 µA), so the two input paths need *different gains*, chosen so the motion terms cancel exactly.
- **Filtering without capacitors.** Resistor ratios alone achieved the rejection, which is a good reminder that cancellation is a design technique and not just filtering.
- **Sensitivity.** The motion rejection (under 0.02 Vpp) depends on resistor matching, which prepared me for the tolerance effects I met in hardware later.
 
### Revisions / Verification
I checked the 1.5 Hz and 3 Hz components of the output separately in simulation, then confirmed the residual motion was below the limit. Gradescope verified the final design.
 
### Growth
This project shifted my thinking from "filter out noise" to "build a second measurement of the noise and subtract it." That idea of reference-based rejection came back in the laser tag receiver, where I used a reference voltage and AC coupling to keep DC from propagating.
 
---
 
## 5. Project 4: Common-Source MOSFET Amplifier
 
**Artifact:** Qucs-S schematic (`.sch`) using a 2N7002, 12 V supply, 1 kΩ source resistance, 100 kΩ load, with the output node named `Vo`.
 
### Goal
Maximize gain (above 40) from a single 2N7002 while staying in the active regime (VGS > Vto + 0.01 and VDS > VGS - Vto + 0.01), respecting VDS, VGS, and ID maximums, using quarter-watt resistors and capacitors under 1 µF, with no resistor or capacitor entirely in series or parallel with another.
 
### Learning
- **Biasing sets everything.** The gate divider and drain/source resistors set the operating point, and the small-signal gain follows from it. A good AC design on a bad DC bias clips or leaves the active region.
- **Gain is limited by the loading.** The source resistance and the 100 kΩ load both reduce the useful gain, so the highest gain came from balancing drain resistance, source degeneration or bypassing, and bias current.
- **Constraints interact.** Pushing gain up raises current and power in the resistors, and the quarter-watt limit and the active-region margin become binding.
 
### Revisions / Verification
I iterated by checking the DC operating point first (is the MOSFET active with margin?), then the AC gain, then each resistor's power. I calculated what resistor values would get me the gain I wanted and then tweaked the value until I got the best output.
 
### Growth
This project taught me that transistor design is a sequence: DC bias, then small-signal gain, then constraint checks. It also taught me not to treat the first passing result as the final design, since maximizing gain required deliberate iteration.
 
---
 
## 6. Project 5: Headphone Driver (Common-Drain Amplifier)
 
**Artifact:** Qucs-S schematic (`.sch`) with a single 2N7002, a 10 V supply, an 18 Ω load named `RL` with output `out`. 
 
### Goal
Drive Soul BYRD in-ear headphones (18 Ω, 100 mW nominal) from an Arduino signal of Vin = Vo(1 + sin(2π·1000t)) with peak current under 1 mA. The output needed about **3.79 Vpp** for 100 mW, which comes from P = V²pp / (8R). The lower the input peak-to-peak, the better the score, and the output had to stay within ±5% when the load doubled to 36 Ω or the frequency changed to 2 kHz.
 
### Learning
- **Why a common-drain stage.** It has a low output resistance, so the output barely changes when the load changes, which is the insensitivity requirement.
- **Power from the amplitude, not the average.** Because the DC is not blocked, average power includes DC, so the spec had to be converted to peak-to-peak (Vpp = 3.79 V).
- **Gain just below 1 sets the input swing.** A source follower has gain near 1, so the input amplitude is bounded below by the output requirement, and a bigger gain means a better score. This directly shaped the design.
- **Active region with total voltages.** The conditions apply to AC plus DC together, so the bias had to leave room for the full swing.
- **Steady state with large capacitors.** I only trusted measurements taken after the output stopped changing (less than 5% change when the time window doubled).
 
### Revisions / Verification
I verified each requirement separately: power (Vpp ≈ 3.79 V), active region at the signal peaks and troughs, load sweep from 18 Ω to 36 Ω, frequency check at 1 kHz versus 2 kHz, and the input-current limit. [Add: your final component values and measured sensitivity numbers.]
 
### Growth
This was the point where I stopped designing for one operating condition and started designing for robustness. Writing each requirement as a pass/fail test, then running all of them after every change, became my standard workflow.
 
---
 
## 7. Capstone: Laser Tag Board
 
**Artifacts:** ngspice receiver design, breadboard receiver and transmitter, KiCad PCB layout, built PCB, and FFT measurements (team report with Dallin Wright).
 
### Goal
Design, build, and test an optical transmitter and receiver for the ECEn 390 laser tag system on a 3.3 V supply. Specifications: **net signal (Vs - Vn) above 100 mV at 40 ft** and **less than 3 dB variation across the player frequencies** (1250 to 3636 Hz). The receiver had to pull a 40 nA signal out of a 1 mA DC background, 400 nA noise at 100 Hz and 20 kHz, and 30 mV of supply noise at a player frequency.
 
### Design approach
- **Photodiode front end.** A 2.7 kΩ resistor converted photodiode current to voltage while keeping the diode reverse biased, and a 22 nF capacitor removed the DC current from the sun and room lights.
- **Two cascaded inverting stages, each with its own high-pass and low-pass pole.** The result is a fourth-order bandpass with high-pass corners near 2.5 to 2.9 kHz and low-pass corners near 6.8 kHz, centered on the 1 to 5 kHz band of interest. Using two stages with moderate gain avoided the heavy distortion we saw from a single high-gain stage, and gave a wider, flatter passband than one large filter.
- **Clean reference and supply.** A small low-pass filter smoothed the 3.3 V rail for the op amp, and a resistor divider with large capacitors created a smooth reference voltage.
- **Transmitter.** A CAT4104 LED driver with a 1.2 kΩ RSET resistor to set about 100 mA through the LED.
 
### Learning
- **Staged design works.** Turning noise off to set the signal level, then adding noise, then adding filtering made problems traceable.
- **Hardware differs from simulation.** The simulated passband peaked near 2 kHz with gain between about 25.6 and 30.4 dB across the sampled player frequencies (a spread of about 4.8 dB). The breadboard and PCB measurements showed a flatter response in the lab's pass/fail metric, since amplitudes were compared against the 0.707 flatness limit.
- **Layout is design.** Footprints, labels, and clearances all affect whether the board can be assembled and debugged.
 
### Revisions / Verification
The design was verified at three stages against the same criteria:
 
| Stage | Net signal (Vs - Vn) | Flatness (limit 0.707) | Max noise |
|---|---|---|---|
| Breadboard | 0.233 V (> 0.033 V min) | 0.157 | 0.109 V |
| PCB | 0.330 V (> 0.033 V min) | 0.346 | 0.120 V |
 
The PCB transmitter FFT showed a clean 2000 Hz carrier, confirming the LED driver. Both the breadboard and the PCB met the specifications. We attributed the stronger PCB signal to better connectivity than a breadboard and to turning off the lab lights during the PCB measurement.
 
**Problems found and fixed on the PCB:**
- A 2 MΩ value had been footprinted as a single resistor, so two resistors had to be squeezed into one footprint.
- The board edges had no room for clamps during soldering.
- The silkscreen did not label electrolytic capacitor polarity.
- A net label was added after the layout was submitted, leaving the second-stage output unrouted to the connector, so we added a jumper wire.
 
### Growth
This project combined everything: simulation, filtering, biasing, op amp limits, and measurement. The biggest lesson was that a design is only finished when it is **manufacturable and testable**. Next time I will do a footprint review against the bill of materials, leave soldering margins, label polarity, run a design rule check after the final schematic change, and keep a single source of truth between schematic and layout. I would also compare simulation and measurement using the same metric (dB spread) so the two are directly comparable.
 
---
 
## Reflection: Growth Across the Semester
 
| Skill | Early semester | End of semester |
|---|---|---|
| Simulation | Confirm a hand calculation | Sweep, measure with equations, and export clean netlists |
| Op amps | Ideal gain formulas | Design around GBW, current limits, headroom, and single supplies |
| Noise | Filter it out | Cancel it, block DC, and place filter poles deliberately |
| Transistors | Not yet used | Bias, check the active region, and meet robustness specs |
| Verification | Check one number | Test every specification separately, then in hardware |
| Documentation | Report results | Explain choices, discrepancies, and lessons clearly |
 
The consistent pattern is that my best results came from stating the specifications up front, checking them one at a time, and being honest about where the simulation, breadboard, and PCB disagreed. That habit is the main thing I will carry forward.
 
 ## Note on AI Use

I have not had AI generate a final product nor have I used AI in my work without completely understanding what the code or circuit is doing. Files generated by AI have been clearly marked. When using AI, I stick to strict rules to guarentee personal code ownership. I have used AI in three main ways while preparing this portfolio and the projects inside of it. 

### Cleanup and Organization
I used AI to brainstorm ways to organize my portfolio and make it look more professional. AI helped me see where I could be more concise and to the point, how I could change the structure of my repo, and what to put first so potential employers could see the important items faster.

### Learning and Revising
When finishing a project, I would pass my code through AI to give me tip on how I could make the code more concise or how I could achieve the same goal in a more efficient way. By doing this, I have been able to learn more complex programming designs, I've been able to see different ways solve the same problem, and better understand coding inconsistencies and vulnerabilities. The changes I would make to the final product after putting it through AI were minimal. 

While debugging code and schematic configurations, if I ever needed help understanding error messages, I would put them through AI to help see better where the problem was.

