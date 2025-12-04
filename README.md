<a id="readme-top"></a>

# GTK WelcomeHome (GTK 4)

## Overview

### Description
GTK WelcomeHome is a desktop graphical version of the WelcomeHome emulator.  
It allows the user to interact with a simulated embedded device through a modern GTK4 interface using:

- A checkbox button 
- A toggle button  
- A LED-like circle (red/grey)  
- A configurable delay entry  
- A configurable analog sensor value  

It replicates the behavior of the embedded version while offering a visual demonstration.

---

## Main Features

- **Graphical Start/Stop Control**  
  A button controlling the emulated device state.

- **LED Circle Display**  
  Turns red when active, grey when inactive.

- **Safety Delay Mechanism**  
  Device becomes *armed* after delay expires.

- **Analog Sensor Simulation**  
  A text field controls the LED color or other behaviors.

- **Timer-based animation**  
  GLib time source toggles LED at regular intervals.

---

### System Architecture:

<table>
    <tbody>
        <tr>
            <th>INPUTS </th>
            <th>MEMORY</th>
            <td>file.bin</td>
            <th>OUTPUTS</th>
        </tr>
        <tr>
            <td rowspan=3> 
                Discrete (Widget btn)<br>     
                Analog (Entry)  
            </td>
            <th colspan=2 rowspan=2>CPU</th>
            <td rowspan=3>
                Discrete state (on/off) <br>
                PWM (color)) 
            </td>
        <tr>
        <tr>
            <td colspan=2 rowspan=4>
                Computer <br>
                GTK (C)  <br>
                gcc 
            </td>
        </tr>
        <tr>
            <th>RTC</th>
            <th>INTERFACES</th>
        </tr>
        <tr>
            <td rowspan=2>computer </td>
            <td  rowspan=2>GUI (gtk)</td>
        </tr>
        <tr>
        </tr>
    </tbody>
</table>

---

## Getting Started

### Requirements
- GCC  
- GTK 4 development libraries  
- pkg-config  

### Setup
1. Clone the repo
   ```sh
   git clone https://github.com/github_username/repo_name.git
   ```
2. Build 
   ```sh
   gcc gtk_welcomehome.c -o gtk_welcomehome.exe `pkg-config --cflags --libs gtk4`
   ```
3. run main emulator code first
   ```sh
   ./gtk_welcomehome.exe
   ```

### Usage
You can send commands via the serial interface:

| Widget              | Description |
|----------------------|-------------|
| Checkbox             | Simulate button pressed/released (`btn in/out`) |
| Button           | Simulate activation (`cmd on/off`) |
| Entry delay    | Set safety delay (s), saved to EEPROM (`set_delay`) |
| Entry analog   | Set analog value (`set_analog`) |
| `sync <timestamp>`   | Synchronize RTC |
---

<!-- ROADMAP -->
## Roadmap
1. [ ] Implement RTC alarms and slot management
2. [ ] Enhance eeprom usage
4. [ ] Improve error handling
---

<!-- LICENSE -->
## License

 This software is published under the terms of the [GNU Lesser General Public License](https://www.gnu.org/licenses/lgpl-3.0.en.html)

<p align="right">(<a href="#readme-top">back to top</a>)</p>