# Week 11: DSP Unit SystemC Modeling for High-Level Synthesis

## 📖 Overview
This repository contains the advanced C++ / SystemC implementation of a **Digital Signal Processing (DSP) unit** developed for **Digital Technique 3**. 

Unlike previous labs that focused on hand-writing structural Register-Transfer Level (RTL) code in Verilog/SystemVerilog, this week's focus was entirely on **High-Level Synthesis (HLS)**. Using SystemC, the mathematical "brain" of the audio pipeline was modeled at a higher level of abstraction. The DSP unit is responsible for processing 24-bit stereo audio streams by applying a programmable 49-tap Finite Impulse Response (FIR) filter and performing dynamic, artifact-free volume scaling.

## 📂 Files Included
- `dsp_unit.cpp` — The core SystemC processing implementation featuring the shift-register delay line, the MAC loop, and the scaling logic.
- `dsp_unit_systemc_wave_T3.png` — QuestaSim Waveform proving flawless volume scaling and bypass operation.
- `dsp_unit_systemc_wave_T4.png` — QuestaSim Waveform showing the exact impulse response (sinc function ripple) of the 49-tap FIR filter.
- `dsp_unit_systemc_wave_T5.png` — QuestaSim Waveform demonstrating the Low-Pass Filter (LPF) frequency sweep attenuation.

---

## 11.1 SystemC Architectural Design
The DSP unit was designed with strict attention to data path widths to prevent bit-overflow during extreme mathematical operations.

### Processing Pipeline
The SystemC `dsp_proc()` thread continuously handles incoming audio through a specific pipeline:
- **Bypass Mode:** If the `filter_cfg` register is disabled, the audio bypasses the FIR filter. To align the decimal points for the volume scaler, the 24-bit input is cast to an 80-bit bucket and shifted left by 31 bits.
- **FIR Filter (MAC Loop):** When active, the audio enters a 49-slot software "conveyor belt" (shift register). A Multiply-Accumulate (MAC) loop multiplies the 49 delayed audio samples by their corresponding 32-bit filter coefficients, storing the massive accumulated sum.
- **Volume Scaler:** The resulting filtered signal is multiplied by a 16-bit volume configuration level (clipped at `0x8000` for 1.0 max volume), and finally shifted right by 46 bits to cleanly truncate the mathematical baggage back into a standard 24-bit output.

### The 80-Bit Accumulator Architecture
A critical design implementation was the use of SystemC's arbitrary precision types (`sc_bigint<80>`) for the accumulators (`acc0` and `acc1`). Standard C++ `int` or `sc_int<64>` data types caused catastrophic bit-overflows because multiplying 24-bit audio by 32-bit coefficients yields 56 bits; accumulating 49 of these products grows the sum to ~62 bits; and the final 16-bit volume scaling pushes the peak value to 78 bits. Using 80-bit accumulators mathematically guaranteed zero data corruption.

---

## 11.2 SystemC Simulation Results

### Scaling & Bypass Test (T3)
Verified the volume scaling logic with the FIR filter bypassed. The waveform shows the left channel (`audio0_out`) smoothly fading *in* from zero to maximum amplitude, while the right channel (`audio1_out`) smoothly fades *out*. This proved the `(acc * level) >> 46` logic works flawlessly.

![T3 Scaling](dsp_unit_systemc_wave_T3.png)
*Figure 1: QuestaSim waveform demonstrating the volume scaling logic with the FIR filters bypassed (Test T3).*

### FIR Impulse Response (T4)
Verified the mathematical accuracy of the FIR filter. The testbench fired a single, maximum-amplitude sample (an impulse) into the left channel, then the right, and then both. The output perfectly traced the shape of the programmed sinc-function coefficients for exactly 49 samples, proving the MAC loop and channel isolation are perfect.

![T4 Impulse](dsp_unit_systemc_wave_T4.png)
*Figure 2: QuestaSim waveform showing the exact impulse response (sinc function ripple) of the 49-tap FIR filter (Test T4).*

### FIR Low-Pass Filter Sweep (T5)
Verified the frequency-domain behavior of the DSP. A continuous frequency sweep (chirp) was injected exclusively into the left channel (`audio0_in`). As the input frequency increased (waves compressing), the output amplitude correctly attenuated to zero, demonstrating textbook Low-Pass Filter (LPF) behavior while the right channel remained perfectly flat (zero cross-talk).

![T5 Sweep](dsp_unit_systemc_wave_T5.png)
*Figure 3: QuestaSim waveform demonstrating the Low-Pass Filter (LPF) frequency sweep attenuation (Test T5).*

---

## 11.3 Observations and Learning

### What I observed
- **The Speed of Bit Growth in DSP:** I observed how rapidly data widths explode in digital signal processing. A simple 24-bit audio wave quickly turned into a 78-bit massive number just by passing through a standard FIR filter and a volume knob. 
- **The Value of High-Level Synthesis:** Writing this complex mathematical pipeline in C++ was significantly faster and more intuitive than attempting to manually track 80-bit adders and shift-registers in raw SystemVerilog. 

### What I learned
- The fundamental architecture of a **SystemC** design environment, including how header definitions (`.h`), implementation files (`.cpp`), and the `sc_main` testbench all link together to simulate hardware.
- How to utilize SystemC arbitrary precision data types (like `sc_bigint<N>`) to solve bit-overflow bugs that would otherwise cause total audio failure and heavy static.

---

## Disclaimer
This repository contains **only a portion of the full laboratory project** and is shared **solely for demonstration and portfolio purposes**.

It is **not intended to be used as a solution reference** for academic coursework or assessments.  
Any reuse should be for learning or professional evaluation only.

---

## Author
**Arafat Miah,**  
Master of Science Student, Electronics  
University of Oulu
