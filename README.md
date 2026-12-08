# Enigma Historical Simulator & Turing-Welchman Bombe (C++17)

A historically accurate C++17 implementation of the WWII Wehrmacht/Luftwaffe **Enigma I**, **Enigma M3**, and 4-rotor **Kriegsmarine M4** cipher machines, paired with a multithreaded **Turing-Welchman Bombe** known-plaintext cryptanalysis engine.

---

## Table of Contents
- [Overview](#overview)
- [Features](#features)
- [Cryptographic Architecture](#cryptographic-architecture)
- [Historical Wiring Tables](#historical-wiring-tables)
- [Project Structure](#project-structure)
- [Build Instructions](#build-instructions)
- [Usage](#usage)
- [Command-Line Reference](#command-line-reference)
- [Historical Verification Vectors](#historical-verification-vectors)
- [Cryptanalysis Methodology & Limitations](#cryptanalysis-methodology--limitations)

---

## Overview

This project models the internal electrical circuitry and mechanical stepping behavior of German military Enigma machines at the contact level (`0`–`25` modular arithmetic) rather than via high-level string substitution. Because the Enigma cipher is reciprocal, running ciphertext through the simulator with the exact starting configuration recovers the original plaintext.

In addition to encryption and decryption across 3-rotor and 4-rotor variants, the repository includes an OpenMP-parallelized **Turing-Welchman Bombe** module capable of recovering unknown rotor orders, starting positions, and plugboard connections from intercepted ciphertexts using known-plaintext cribs.

---

## Features

### Cipher Machine Simulation
- **Hardware-Accurate Signal Path:** Models electrical contacts (`0`–`25`) through the entry wheel, plugboard, stepping rotors, reflector, inverse rotor return path, and exit plugboard.
- **Authentic Stepping & Double-Stepping:** Implements the mechanical pawl-and-ratchet turnover system, including the middle-rotor double-stepping anomaly and dual-notch naval rotors (`VI`, `VII`, `VIII`).
- **Ringstellung & Grundstellung:** Supports independent internal alphabet ring offsets (`Ringstellung`) and initial window positions (`Grundstellung`).
- **Multi-Model Support:**
  - **Enigma I / M3 (3-Rotor):** Rotors `I`–`VIII` paired with reflectors `UKW-B` or `UKW-C`.
  - **Kriegsmarine M4 (4-Rotor):** Stationary fourth thin rotors (`Beta` or `Gamma`) paired with thin reflectors (`UKW-B Thin` or `UKW-C Thin`), preserving backwards compatibility with 3-rotor Enigma M3 networks when `Beta` is set to position `A` and ring `A`.
- **Plugboard (Steckerbrett):** Configurable reciprocal letter swaps with strict validation against duplicate connections, self-mapped contacts, or more than 13 pairs.
- **Interactive CLI & Headless Modes:** Includes both an interactive menu with live rotor window readouts and a headless command-line interface supporting `.txt` file I/O.

### Turing-Welchman Bombe Cryptanalysis
- **Known-Plaintext Crib Attack:** Recovers unknown rotor permutations (`60` combinations across Rotors `I`–`V`), starting window positions (`17,576` states), and plugboard pairs from an intercepted message and a suspected plaintext crib.
- **No-Self-Encryption Filter:** Eliminates invalid crib alignments where any plaintext character matches the corresponding ciphertext character.
- **Diagonal Board Logical Deduction:** Constructs a crib menu graph and performs breadth-first constraint propagation with reciprocal plugboard symmetry checks to prune contradictory rotor configurations.
- **High-Throughput OpenMP Parallelism:** Precomputes per-step scrambler lookup tables and uses stack-allocated BFS queues across CPU threads to evaluate over one million Enigma states in milliseconds.

---

## Cryptographic Architecture

### Single-Keypress Signal Flow
When a key `c` (`A`–`Z`) is pressed:
1. **Mechanical Stepping:** Before the electrical circuit closes, the rightmost rotor advances by one step. If the middle rotor sits on its turnover notch, both the middle and left rotors advance (the double-step). Otherwise, if the rightmost rotor sits on its turnover notch, the middle rotor advances. In M4 mode, the fourth (`Beta`/`Gamma`) rotor remains stationary.
2. **Plugboard Entry (`Steckerbrett`):** Swaps the input contact `0`–`25` if connected; otherwise passes it unchanged.
3. **Forward Rotor Pass (`Right -> Middle -> Left [-> Fourth]`):** Each rotor transforms contact `x` according to its rotational position `P` and ring setting `R`:
   \[\text{out} = \left( W_{\text{fwd}}\left[(x + P - R) \bmod 26\right] - P + R \right) \bmod 26\]
4. **Reflector (`Umkehrwalze`):** Maps the signal to a paired contact and reverses its direction. No contact maps to itself.
5. **Backward Rotor Pass (`[Fourth ->] Left -> Middle -> Right`):** Applies the inverse wiring table \(W_{\text{bwd}}\) using the same `(P - R)` offset adjustment.
6. **Plugboard Exit:** Applies the reciprocal plugboard swap a final time.

---

## Historical Wiring Tables

| Component | Wiring (`A` through `Z`) | Turnover Notch(es) | Model |
| :--- | :--- | :--- | :--- |
| **Rotor I** | `EKMFLGDQVZNTOWYHXUSPAIBRCJ` | `Q` (`Q` -> `R`) | Enigma I / M3 / M4 |
| **Rotor II** | `AJDKSIRUXBLHWTMCQGZNPYFVOE` | `E` (`E` -> `F`) | Enigma I / M3 / M4 |
| **Rotor III** | `BDFHJLCPRTXVZNYEIWGAKMUSQO` | `V` (`V` -> `W`) | Enigma I / M3 / M4 |
| **Rotor IV** | `ESOVPZJAYQUIRHXLNFTGKDCMWB` | `J` (`J` -> `K`) | Enigma I / M3 / M4 |
| **Rotor V** | `VZBRGITYUPSDNHLXAWMJQOFECK` | `Z` (`Z` -> `A`) | Enigma I / M3 / M4 |
| **Rotor VI** | `JPGVOUMFYQBENHZRDKASXLICTW` | `Z`, `M` | Kriegsmarine M3 / M4 |
| **Rotor VII** | `NZJHGRCXMYSWBOUFAIVLPEKQDT` | `Z`, `M` | Kriegsmarine M3 / M4 |
| **Rotor VIII** | `FKQHTLXOCBJSPDZRAMEWNIUYGV` | `Z`, `M` | Kriegsmarine M3 / M4 |
| **Beta** | `LEYJVCNIXWPBQMDRTAKZGFUHOS` | Stationary | Kriegsmarine M4 |
| **Gamma** | `FSOKANUERHMBTIYCWLQPZXVGJD` | Stationary | Kriegsmarine M4 |
| **UKW-B** | `YRUHQSLDPXNGOKMIEBFZCWVJAT` | Stationary | Enigma I / M3 |
| **UKW-C** | `FVPJIAOYEDRZXWGCTKUQSBNMHL` | Stationary | Enigma I / M3 |
| **UKW-B Thin** | `ENKQAUYWJICOPBLMDXZVFTHRGS` | Stationary | Kriegsmarine M4 |
| **UKW-C Thin** | `RDOBJNTKVEHMLFCWZAXGYIPSUQ` | Stationary | Kriegsmarine M4 |

---

## Project Structure

```text
enigma-cpp/
├── include/
│   ├── Bombe.hpp           # Turing-Welchman Bombe cryptanalysis declarations
│   ├── EnigmaMachine.hpp   # 3-rotor and 4-rotor machine orchestration
│   ├── Plugboard.hpp       # Steckerbrett reciprocal substitution layer
│   ├── Reflector.hpp       # Umkehrwalze reflector component
│   └── Rotor.hpp           # Walzen wiring, ring offset, and turnover logic
├── src/
│   ├── Bombe.cpp           # OpenMP-parallel Bombe solver and BFS deduction engine
│   ├── EnigmaMachine.cpp   # Stepping mechanism and full circuit routing
│   ├── Plugboard.cpp       # Plugboard initialization and pair validation
│   ├── Reflector.cpp       # Reflector mapping implementation
│   ├── Rotor.cpp           # Modular rotor forward/backward transformations
│   └── main.cpp            # Interactive CLI, presets, and flag parser
├── Makefile
└── README.md


## Build Instructions

### Prerequisites
- **Compiler:** `g++` (GCC 7+) or `clang++` with C++17 support
- **OpenMP Runtime:** `libgomp` (included with standard Linux GCC installations)
- **Build Automation:** GNU `make`

### Compiling
```bash
make clean && make
```

The `Makefile` builds with `-std=c++17 -O3 -march=native -fopenmp` to enable auto-vectorization and multi-core execution for Bombe cryptanalysis.

To remove compiled binaries:
```bash
make clean
```

---

## Usage

### 1. Interactive Terminal Mode
Launch the program without arguments to enter the interactive menu:
```bash
./enigma
```

Available menu actions:
1. **Encrypt / Decrypt (Console):** Process text directly from standard input while displaying starting and ending rotor window positions.
2. **Encrypt / Decrypt (`.txt` File):** Read plaintext or ciphertext from a `.txt` file and write processed output to disk.
3. **Reset Rotors:** Return all rotors back to their configured starting positions (`Grundstellung`).
4. **Configure Machine:** Select Enigma I/M3 or Kriegsmarine M4, reflector, rotor order, ring settings, starting positions, and plugboard pairs.
5. **Load 1941 Operation Barbarossa Preset:** Configures Enigma I with the July 7, 1941 Wehrmacht key sheet.
6. **Load 1942 U-264 Naval Preset:** Configures Kriegsmarine M4 with the 1942 U-boat weather key sheet.
7. **Run Bombe Demo:** Simulates an intercepted `WETTERBERICHT` broadcast and runs the multithreaded Bombe to recover the secret rotor order, start position, and plugboard wiring.
8. **Crack Custom Ciphertext:** Run a known-plaintext Bombe attack against user-supplied ciphertext and crib.
9. **Toggle 5-Letter Grouping:** Switch between traditional 5-character military signal groups and continuous text.

### 2. Command-Line Interface (Headless Mode)

#### Encrypt or Decrypt Direct Text
```bash
./enigma --rotors 2,4,5 --rings BUL --pos BLA --reflector B \
         --plugs AV,BS,CG,DL,FU,HZ,IN,KM,OW,RX \
         --text "EDPUD NRGYS ZRCXN UYTPO MRMBO FKTBZ REZKM"
```

#### Kriegsmarine M4 (4-Rotor) Decryption
```bash
./enigma --m4 --reflector B-THIN --fourth BETA --rotors 2,4,1 \
         --rings AAAV --pos VJNA \
         --plugs AT,BL,DF,GJ,HM,NW,OP,QY,RZ,VX \
         --text "NCZW VUSX PNYM HZXQ"
```

#### Process `.txt` Files
```bash
./enigma --rotors 1,2,3 --rings AAA --pos AAA --in message.txt --out encrypted.txt
```

#### Run Bombe Known-Plaintext Attack
```bash
./enigma --crack --reflector B --crib WETTERBERICHT --text "<INTERCEPTED_CIPHERTEXT>"
```

---

## Command-Line Reference

| Flag | Argument | Description |
| :--- | :--- | :--- |
| `--m4` | None | Enable 4-rotor Kriegsmarine M4 mode |
| `--reflector` | `B`, `C`, `B-THIN`, `C-THIN` | Select reflector variant (default: `B`, or `B-THIN` with `--m4`) |
| `--fourth` | `BETA`, `GAMMA` | Select stationary fourth rotor for M4 mode (default: `BETA`) |
| `--rotors` | `R1,R2,R3` | Comma-separated rotor numbers `1`–`8` from Left to Right |
| `--rings` | `CHARS` | Ring settings (`3` letters for I/M3, `4` letters for M4) |
| `--pos` | `CHARS` | Starting window positions (`3` letters for I/M3, `4` letters for M4) |
| `--plugs` | `PAIRS` | Comma-separated plugboard pairs (e.g., `AV,BS,CG`) |
| `--text` | `STRING` | Input text to encrypt or decrypt |
| `--in` | `FILE` | Read input message from a `.txt` file |
| `--out` | `FILE` | Write output message to a `.txt` file |
| `--nogroup` | None | Output continuous characters without 5-letter spacing |
| `--crack` | None | Execute Turing-Welchman Bombe key recovery |
| `--crib` | `WORD` | Known-plaintext crib required when using `--crack` |
| `--help`, `-h` | None | Print command-line usage summary |

---

## Historical Verification Vectors

All machine modes have been verified against standard test vectors and documented WWII intercepts:

1. **Baseline Wiring & Stepping Vector:**
   - **Model:** Enigma I (`I-II-III`, `UKW-B`, Rings `AAA`, Position `AAA`, Empty Plugboard)
   - **Plaintext:** `AAAAA`
   - **Ciphertext:** `BDZGO`
2. **1941 Operation Barbarossa Intercept (Wehrmacht Enigma I):**
   - **Model:** Enigma I (`II-IV-V`, `UKW-B`, Rings `BUL`, Position `BLA`)
   - **Plugboard:** `AV BS CG DL FU HZ IN KM OW RX`
   - **Ciphertext:** `EDPUD NRGYS ZRCXN UYTPO MRMBO FKTBZ REZKM LXLVE FGUEY SIOZV EQMIK UBPMM YLKLT TDEIS MDICA GYKUA CTCDO MOHWX MUUIA UBSTS LRNBZ SZWNR FXWFY SSXJZ VIJHI DISHP RKLKA YUPAD TXQSP INQMA TLPIF SVKDA SCTAC DPBOP VHJK`
   - **Decrypted Output:** `AUFKLXABTEILUNGXVONXKURTINOWAXKURTINOWAXNORDWESTLXSEBEZXSEBEZXUAFFLIEGERSTRASZERIQTUNGXDUBROWKIXDUBROWKIXOPOTSCHKAXOPOTSCHKAXUMXEINSAQTDREINULLXUHRANGETRETENXANGRIFFXINFXRGTX`
3. **1942 U-264 Naval Weather Intercept (Kriegsmarine M4):**
   - **Model:** Kriegsmarine M4 (`Beta-II-IV-I`, `UKW-B Thin`, Rings `AAAV`, Position `VJNA`)
   - **Plugboard:** `AT BL DF GJ HM NW OP QY RZ VX`
   - **Ciphertext:** `NCZW VUSX PNYM HZXQ`
   - **Decrypted Output:** `VONV ONJL OOKS JHFF`

---

## Cryptanalysis Methodology & Limitations

- **Diagonal Board Deduction:** For each candidate rotor order and window setting, the Bombe selects the highest-degree vertex in the crib graph and tests all `26` possible plugboard wire assignments. Deductions propagate across crib edges via breadth-first search while enforcing reciprocal symmetry (\(P(X) = Y \iff P(Y) = X\)). If all `26` hypotheses produce a contradiction, the rotor state is discarded.
- **Ringstellung Assumption:** Consistent with historical Bletchley Park Bombe operation, `Bombe::crack` searches rotor orders (`I`–`V`) and ground positions (`AAA`–`ZZZ`) assuming ring settings of `AAA`. When an intercepted message uses non-`AAA` ring settings, the recovered `Grundstellung` window letters shift proportionally to the ring offset while still decrypting message segments between middle-rotor turnovers.
- **Crib Length & Closure Density:** Longer cribs (`12+` letters such as `WETTERBERICHT` or `OBERKOMMANDO`) create closed loops in the crib graph that eliminate false positives. Shorter cribs (`5`–`7` letters) yield fewer graph cycles and may return multiple candidate stops requiring manual inspection.
