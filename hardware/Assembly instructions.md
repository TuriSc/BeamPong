# Assembly guide

## Schematic and pin configuration

| Component       | GPIO Pin | Description       |
| --------------- | -------- | ----------------- |
| LED Strip Data  | 2        | WS2812B data line |
| I2S DIN (Data)  | 10       | I2S data output   |
| I2S BCK (Clock) | 11       | I2S bit clock     |
| I2S LRCK (WS)   | 12       | I2S word select   |
| Player 1 Red    | 15       | Button input      |
| Player 1 Green  | 14       | Button input      |
| Player 1 Blue   | 13       | Button input      |
| Player 2 Red    | 8        | Button input      |
| Player 2 Green  | 7        | Button input      |
| Player 2 Blue   | 6        | Button input      |

All pins are configurable in `config.h`.

![Schematic](Beampong-schematic.png)

[Schematic, PDF](Beampong-schematic.pdf)

## BOM and required tools

![BOM](images/00.jpg)

![Tools](images/00b.jpg)

## Beampong assembly instructions

- **Flash the firmware onto the Pico.**
  
  - Hold BOOTSEL while connecting the USB cable to open the RPI-* folder.
  - Copy to the RPI-* folder the correct Beampong-*.uf2 for your Pico version.

- **Solder the two wires to the speaker.**
  
  - Observe polarity markings on the speaker.
  
![01](images/01.jpg)

- **Solder the three wires to the LED strip.**
  
  - Connect to V+, GND, and Data In pads on the LED strip.

![02](images/02.jpg)

- **Push the LED covers into their sockets on the enclosure.**
  
  - Tip: if you feel that some of them are too loose, you can gently weld them in place using the tip of your soldering iron set at 200°C. Just two "spots" will do.

![03](images/03.jpg)

- **Move the two halves of the enclosure together. Add the LED strip with the input side closer to the half of the enclosure that will hold the circuit.**
  
  - Secure it with the two LED strip tabs.
  - Tip: remove both the adhesive film and its backing. Dab a little talco powder to neutralize any traces of glue.

![04](images/04.jpg)

- **Place the speaker in its socket and secure it by screwing in the speaker holder with four M2*4 screws.**

![05](images/05.jpg)

- **Place the inner frame into the enclosure.**

![06](images/06.jpg)

- **Solder the wires to the power switch.**
  
  - Pass the wires through the enclosure opening **before** soldering components together.
  - On one terminal of the switch, solder a short wire connecting to OUT+ on the TP4056 charging module board.
  - On the other terminal of the switch, solder three wires: one will go to the I2S DAC amplifier module Vin, one to VSYS on the Pico, and one (solder both ends now) is the V+ on the LED strip.

![07](images/07.jpg)

- **Solder the remaining wires on the TP4056 charging module board.**
  
  - Solder the two battery wires to the BAT+ and BAT- pins (**Don't connect the battery yet**). Twist them together and pass them under the inner frame.
  - Solder three wires going from OUT-: one to the amplifier module GND, one to GND on the Pico, and one to GND on the LED strip.

![08](images/08.jpg)

- **Place the TP4056 charging module in its socket and secure it with two M1 screws.**

![09](images/09.jpg)

- **Solder the wires on the amplifier module.**
  
  - Solder three wires to DIN, BCK, and LRCK on the I2S DAC amplifier module and solder the other ends to the Pico, respectively to GPIOs 10, 11, and 12.
  - Solder the Vin and GND wires coming from the TP4056 to their corresponding pins on the amplifier module.

![10](images/10.jpg)

![11](images/11.jpg)

- **Solder the two speaker wires to the amplifier.**
  
  - Twist them together before soldering.
  - Make sure to match the polarity.
  - Place the amplifier into its socket and secure it with two M2*4 screws.

![12](images/12.jpg)

- **Assemble the colored caps on the 12x12mm tactile switches, and slide them into their sockets.**
  
  - The order is red, green, blue, so that each player has red to their left and blue to their right.
  - Place the switch cap holders over each switch, and if required by the tolerances of your print, use your soldering iron set at 200°C to weld them in place from the inside.

![13](images/13.jpg)

![14](images/14.jpg)

- **Solder wires to the 12x12mm tactile switches.**
  
  - Each group of three shares a common GND connected in a daisy-chain to one of Pico's GND pins.
  - Solder each switch to a pin of the Pico as follows:
    - For player 1 (circuit side): red to GPIO 15, green to GPIO 14, blue to GPIO 13
    - For player 2 (battery side): red to GPIO 8, green to GPIO 7, and blue to GPIO 6

![15](images/15.jpg)

![15b](images/15b.jpg)

![15c](images/15c.png)

- **Solder LED data and power wires on the Pico.**
  
  - Solder the data wire of the LED strip to GPIO 2 on the Pico.
  - Solder the power wire coming from the switch to VSYS on the Pico.
  - Solder the GND wire coming from the TP4056 module to one of the GND pins on the Pico.
  - Place the Pico in its socket and secure it with four M2*4 screws.

![16](images/16.jpg)

- **Using your soldering iron, add the four threaded inserts to the enclosure.**

![17](images/17.jpg)

- **Place the battery into its socket on the back of the lid.**
  
  - It should go on the half of the enclosure that does not contain the circuit.
  - Solder the two battery wires to the TP4056 charging module, observing correct polarity (red to BAT+, black to BAT-).

![18](images/18.jpg)

- **Glue the logo to the side of the enclosure.**
  
  - Tip: clamp the logo in place while the glue is still wet for a stronger bond.

![19](images/19.jpg)

- **Slide in the two halves of the lid so that they lock in place.**
  
  - Secure them with four countersunk M2.5*4 screws.

![20](images/20.jpg)

- **Add rubber feet to the bottom of enclosure.**

![21](images/21.jpg)

- **Print and cut out the instruction sheet and glue it to the bottom of the enclosure.**

- **Start playing!**

![22](images/22.jpg)
