# 🚗 Steering Wheel Control Interface for Pioneer Radios

This project lets you use your car's steering wheel buttons to control a Pioneer radio via an Arduino and a **MCP41100 digital potentiometer**.

---

## 📦 What This Project Does

- Reads analog signals from your car’s steering wheel controls.
- Smooths and debounces the input for reliable button detection.
- Sends the correct resistance to your Pioneer radio using a digital potentiometer (MCP41100) over SPI.
- Easily calibrate for your specific car with debug output.

---

## 🛠️ Hardware Required

- **Arduino** (Uno, Nano, etc.)
- **MCP41100-E/P Digital Potentiometer**
- Steering wheel button resistor ladder (from your car)
- Pioneer radio with wired remote input (3.5mm jack)
- Jumper wires, breadboard, or PCB

---

## 🔗 Reference Links

- [Instructables: Digital Potentiometer MCP41100 and Arduino](https://www.instructables.com/Digital-Potentiometer-MCP41100-and-Arduino/)
- [Arduino Forum: Steering Wheel Remote Audio Control](https://forum.arduino.cc/t/steering-wheel-remote-audio-control/223878/6)

---

## ⚡ Wiring Diagram

| MCP41100 Pin | Connects to          | Arduino Pin       | Notes                     |
|--------------|---------------------|-------------------|---------------------------|
| CS           | Chip Select         | D10               | SPI CS                    |
| SCLK         | Clock               | D13               | SPI SCK                   |
| DI           | Data In (MOSI)      | D11               | SPI MOSI                  |
| PBO, GND     | Audio Jack GND      | GND               | Common ground             |
| PW0          | Pioneer Jack Tip    | -                 | Audio input to radio      |
| VCC          | 5V                  | 5V                | Power                     |
| A4           | Steering Wheel Out  | A4                | Analog input from car     |

**Note:**  
- **5V** from Arduino goes to the car's steering wheel input cable.  
- **A4** reads the car's steering wheel output cable.

---

## 🧑‍💻 Software Overview

- Written in C++ for Arduino.
- Uses [SPI.h](https://www.arduino.cc/reference/en/libraries/spi/) for communication.
- Includes analog smoothing, non-blocking debounce, and debug mode.

---

## 🚦 Usage

1. **Wire the hardware** as shown above.
2. **Upload the code** to your Arduino.
3. **Open the Serial Monitor** at 9600 baud to see debug output.
4. **Press steering wheel buttons** and observe the output.  
   - The debug output shows raw and smoothed analog values, detected button, and ohm value.
5. **Calibrate** if necessary:
   - Adjust the `minADC` and `maxADC` values in the `BUTTONS[]` array in the code to match your actual button readings (use debug output for guidance).

---

## 🛠️ Calibration Example

```cpp
const ButtonConfig BUTTONS[] = {
  //   min   max   potValue   label             ohm value
  {507, 509, 42,  "Volume Up",    "16kOhm"},
  {510, 511, 62,  "Volume Down",  "24kOhm"},
  {496, 498, 28,  "Previous Track","11kOhm"},
  {502, 505, 21,  "Next Track",   "8kOhm"},
  {487, 487, 4,   "Mode",         "1.6kOhm"},
  {465, 465, 8,   "Mute",         "3kOhm"}
};
```
- Use the Serial Monitor to find your button's analog values and update `minADC` and `maxADC` as needed.

---

## 🧪 Debug Mode

- Set `#define DEBUG_MODE 1` at the top of the code to enable Serial output for calibration.
- Set it to `0` for normal operation (no Serial output).

---

## 📝 Example Serial Output

```
Raw: 508 | Smoothed: 507 | Button: Volume Up [507-509] 16kOhm
Raw: 511 | Smoothed: 510 | Button: Volume Down [510-511] 24kOhm
Raw: 465 | Smoothed: 465 | Button: Mute [465-465] 3kOhm
```

---

## 📋 Tips

- **Button not detected?**  
  Adjust your button’s `minADC`/`maxADC` range using the debug output.
- **Radio not responding?**  
  Double-check wiring, especially GND and the connections to the radio’s remote jack.
- **Want to add more buttons?**  
  Just add more entries to the `BUTTONS[]` array.

---

## 📜 License

MIT License.  
Feel free to use, modify, and share!

---

## 🤝 Credits

- [Instructables: Digital Potentiometer MCP41100 and Arduino](https://www.instructables.com/Digital-Potentiometer-MCP41100-and-Arduino/)
- [Arduino Forum: Steering Wheel Remote Audio Control](https://forum.arduino.cc/t/steering-wheel-remote-audio-control/223878/6)