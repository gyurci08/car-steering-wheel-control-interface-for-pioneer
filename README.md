# Steering wheel control interface for Pioneer
 You should check this links, to create the electronics: 
	https://www.instructables.com/Digital-Potentiometer-MCP41100-and-Arduino/
		and
	https://forum.arduino.cc/t/steering-wheel-remote-audio-control/223878/6

This code used to control the digital potentiometer
  MCP41100-E/P connected to  arduino Board.
  
  CS    		 --   D10
  
  SCLK    		 --   D13
  
  DI    		 --   D11
  
  PBO, Audio jack GND    --   GND
  
  PW0    		 --   Pioneer radio over jack tip.
  
  5v    		 --   Car's steering wheel input cable.
  
  A4    		 --   Car's steering wheel output cable.

## Tuning & calibration

The sketch rejects noise with median sampling + a stability debounce, repeats
volume while held, and fires the other buttons once per press.

To adapt the ADC thresholds to your own car:

1. Set `#define DEBUG_CALIBRATION 1` at the top of the `.ino` and flash.
2. Open the Serial Monitor at 9600 baud. The sketch streams the median ADC
   value with running `min/max/avg` and the matched button name.
3. Press each button and read off the stable center value, then update the
   `center` (and `tolerance` if needed) fields in the `BUTTONS[]` table.
4. Set `DEBUG_CALIBRATION` back to `0` and reflash for normal use.

Other tunables (sample count, debounce, pulse width, repeat timing) are grouped
in the configuration block at the top of the sketch.
