---
layout: default
title: Arduino 3D Scanner — Innovator Journal
permalink: /arduino-3d-scanner-journal/
---

[← Back to my homepage](https://MatthewMa11.github.io/)

# Arduino 3D Scanner — Innovator Journal

Entry 1: Spinning 2D scanner  
Minimum testable prototype

## My goal for this prototype

For the first stage of my 3D scanner project, I am working toward a simple spinning 2D scanner using an Arduino Uno, an SG90 servo, and an ultrasonic distance sensor. My goal is to turn the sensor, measure distance at different angles, and send the readings to a computer.

This is my minimum testable prototype: a small version that lets me check whether movement and distance sensing work together before adding more complexity. The SG90 sweeps back and forth across a limited angle rather than rotating continuously. This first entry records the initial code and the tests I plan to carry out.

## Components and wiring

| Component or signal | Purpose or connection |
| --- | --- |
| Arduino Uno | Controls the scan and sends readings over USB |
| SG90 servo | Turns the sensor through the scanning plane |
| Servo signal | Arduino D9 |
| Ultrasonic sensor TRIG | Arduino D7 |
| Ultrasonic sensor ECHO | Arduino D6 |
| Ground | Sensor and servo supply share Arduino GND |
| Sensor mount and base | Keep the sensor aligned and the scanner steady |

The trigger and echo pins in my code are for an ultrasonic distance sensor. I need to confirm its model and power requirements when wiring it. The servo also needs a suitable power supply and a common ground with the Arduino.

### My wiring setup

I used circuitio.io to help me wire the SG90 servo motor to the Arduino Uno. I used its wiring guidance as a reference for connecting the motor to the board. The diagram below documents my wiring setup.

![Wiring diagram showing my Arduino Uno connected to an HC-SR04 ultrasonic sensor and an SG90 servo through a breadboard](https://raw.githubusercontent.com/MatthewMa11/MatthewMa11.github.io/main/arduino-3d-scanner-wiring.png)

*This diagram shows how I wired the Arduino Uno, HC-SR04 ultrasonic distance sensor, and SG90 servo using a breadboard.*

## Development process

I used ChatGPT to generate the initial Arduino code for this prototype. The AI-generated code gave me a starting point for moving the servo, taking distance readings, and sending the results to the computer. I then reviewed how the code works, as explained below, and planned tests to check it with my hardware.

The code follows a simple sequence: move the servo, wait briefly, measure distance, and print the result. Keeping these steps together makes it easier to understand how each reading relates to the direction of the sensor.

My loop runs from -90° to +90° in 2° steps. Adding 90 to the scan angle converts that range into servo commands from 0° to 180°. This gives 91 measurement positions in a sweep. I will check the actual usable range once the sensor is mounted.

After each move, the code waits 50 milliseconds before taking a reading. That delay is a starting point to test; the sensor must settle before its measurement is useful.

## Code explanation

The Arduino sends a short pulse through the trigger pin, then measures the echo pulse with pulseIn. The calculation multiplies the echo time by 0.0343 and divides by two to estimate distance in centimetres. The division accounts for sound travelling to the object and back.

The program prints each measurement as angle,distance at 115200 baud. These pairs will let me plot a 2D scan on the computer.

### My initial code

```cpp
#include <Servo.h> 
 
Servo s; 
int trig = 7, echo = 6; 
 
void setup() { 
  Serial.begin(115200); 
  s.attach(9); 
  pinMode(trig, OUTPUT); 
  pinMode(echo, INPUT); 
} 
 
void loop() { 
  for (int a = -90; a <= 90; a += 2) { 
    s.write(a + 90); 
    delay(50); 
 
    digitalWrite(trig, LOW); 
    delayMicroseconds(2); 
    digitalWrite(trig, HIGH); 
    delayMicroseconds(10); 
    digitalWrite(trig, LOW); 
 
    long t = pulseIn(echo, HIGH); 
    float d = t * 0.0343 / 2; 
 
    Serial.print(a); 
    Serial.print(","); 
    Serial.println(d); 
  } 
}
```

## Testing and documenting the prototype

My first test will use a flat object at a known distance. I will compare the sensor reading with a ruler measurement, repeat the scan, and check whether changing the object's position changes the readings as expected.

I will also check the servo's return movement. At the end of the sweep, the code commands it back from 180° to 0°. That large movement may need more settling time than the smaller scan steps. A missing echo is another case to check because the current code can print zero when pulseIn times out.

## Reflection and next steps

Reviewing this code helped me understand how a loop can connect motor movement with sensor input. A distance reading becomes more useful when I know the angle at which it was taken. I also learned why timing matters: the servo needs time to move, and the sensor needs time to receive an echo.

This prototype measures one scanning plane. My next step is to test that plane reliably and plot the readings. Later entries will document improvements and the additional controlled movement needed to build toward a 3D scanner.




## Entry 2: Stepper motor troubleshooting and infrared sensor wiring

In this stage of our 3D scanner project, we worked on a stepper motor circuit and a Sharp infrared distance sensor separately. Our main progress was getting one stepper motor running after about two classes of troubleshooting. We also prepared the sensor wiring and learned how its output relates to distance.

### First motor attempt made it smoke

First, we connected the entire stepper motor circuit without setting the driver's current limit. When we powered it, the driver burned out and produced smoke. Some wires became hot enough for their insulation to melt, and several stuck together. We quickly unplugged the circuit.

We suspected that leaving the current limit unset allowed too much current and cause to the failure. The smoke and melted insulation showed that something was seriously hot, but those observations alone could not tell us whether the cause was the current setting, a wiring fault, or another electrical problem. We suspect that too much electricity was passing through and the driver was not able to take it; therefore, the electricity was trapped inside the wire and caused it to melt. The heat sink of the Driver was also extremely hot, as when I touched the heat sink, it almost burned my skin.

This experience taught us that we need to check the driver's settings before running the motor. Any damaged wires need replacing before another test, and wiring changes should be made with power disconnected, and watch carefully where the 12V and the 5V power go.

### Overall motor, driver, and Arduino connections

![Our overall stepper motor circuit, with the Arduino at the lower left, the driver on the breadboard, and the motor on the right](/assets/arduino-3d-scanner/motor-driver-arduino-connections.jpg)

*Our motor test setup, showing the Arduino, breadboard-mounted driver, and stepper motor.*

We used two separate power rails on the breadboard. One rail received **12 V from an external power supply** for the motor side of the driver. The other received **5 V from the Arduino** for the driver's logic side. The Arduino sends the control signals, while the driver switches current through the motor's coils using the external supply. This separates the motor's power needs from the Arduino's control role, as shown in [Pololu's A4988 wiring guide](https://www.pololu.com/product/1182#power-connections).

| Connection | Role in our setup |
| --- | --- |
| External 12 V rail | Supplies the driver's motor-power input, VMOT |
| Arduino 5 V rail | Supplies the driver's logic-power input, VDD |
| Common ground | Joins the external supply negative, driver GND, and Arduino GND so the control signals have the same reference |
| Arduino control wires | Carry STEP and DIR signals to control movement |
| Motor wires | Connect the motor's two coils to the driver's outputs |

The **12 V and 5 V positive rails stay separate**. Sharing ground does not mean joining the two positive supplies. The 12 V motor supply must not be connected to the Arduino's 5 V pin or the driver's logic inputs.

#### Wiring diagram we followed  

![Wiring reference showing an Arduino Mega connected to an A4988 stepper driver, external motor supply, capacitor, and stepper motor](/assets/arduino-3d-scanner/motor-driver-wiring-reference.png)

*The wiring diagram we used as a connection reference, credited in the image to How To Mechatronics. The drawing shows an Arduino Mega; our build photos show an Arduino Uno.*

This diagram shows the overall layout we followed: the motor's two coil pairs connect to the driver, the external supply powers the motor side, and the Arduino provides logic power and STEP and DIR control signals. It also shows the shared ground and a capacitor across the motor supply. On our Uno, the control connections need to match the Arduino pins used in our test code.

### Why we connected SLEEP and RESET

![Close-up of the breadboard-mounted stepper driver showing the wiring around its SLEEP and RESET pins](/assets/arduino-3d-scanner/driver-sleep-reset-connection.jpg)

*Close-up of the driver wiring. We linked SLEEP and RESET with a jumper as part of getting the motor working.*

We found that the motor would not run in our setup until we connected the driver's **SLEEP and RESET pins to each other**. These pins control whether the driver is ready to operate, so supplying power and sending movement commands is not enough by itself.

On an A4988-type driver, both inputs are **active LOW**. A LOW on SLEEP puts the chip into a low-power state and turns off the motor outputs. A LOW on RESET resets the internal step sequence, turns off the outputs, and causes STEP commands to be ignored. Both pins must therefore be HIGH for normal stepping. These functions are described in the [Allegro A4988 data sheet](https://www.allegromicro.com/-/media/files/datasheets/a4988-datasheet.pdf).

On an A4988 carrier with a pull-up on SLEEP, linking RESET to SLEEP also brings RESET HIGH instead of leaving it floating at an undefined voltage. [Pololu describes this connection](https://www.pololu.com/product/1182#control-inputs) for its carrier. An undefined or LOW RESET signal is a likely explanation for why our motor did not respond before we added the jumper.

The important condition is that **both pins are held HIGH at the correct logic voltage**. Joining two pins that are both LOW would still leave the driver unable to run; holding them HIGH separately is another valid arrangement. In our 5 V logic setup, these control pins belong to the logic side, not the 12 V motor rail. This helped us understand why one small control connection could stop the whole motor circuit from working.

### Setting the driver with a multimeter

We switched to another driver and used a multimeter while adjusting the small screw on the driver's potentiometer. We set the meter to measure DC voltage, connected the black probe to GND, and connected the red probe to the metal part of a screwdriver touching the adjustment screw. To adjust the current limit, we rotated the screwdriver to turn the potentiometer screw while watching the voltage reading.

For our motor and driver setup, we adjusted the reference voltage to approximately **1.2 V**. The multimeter in the photo reads **1.206 V**, which is close to our 1.2 V target.

![Adjusting the stepper motor driver's potentiometer with a screwdriver while the multimeter displays 1.206 V](/assets/arduino-3d-scanner/driver-vref-adjustment.jpg)

*Our driver adjustment setup, with the multimeter showing approximately 1.2 V.*

Our adjustment reference is the YouTube guide [Control a NEMA 17 Stepper Motor with A4988 Driver and Arduino — Full Guide](https://www.youtube.com/watch?v=wcLeXXATCR4), which demonstrates how to adjust the driver's current limit. It provides a video reference alongside our multimeter photo and the approximately 1.2 V reference-voltage setting recorded above.

The voltage used for this adjustment is called the reference voltage, or VREF. It is used to set the current limit; the meter is not directly measuring the motor current in this setup. The correct VREF depends on the particular driver board and the motor's rated current. For example, [Pololu's A4988 documentation](https://www.pololu.com/product/1182#current-limiting) explains how its reference voltage relates to the limit. We need to use the instructions for our actual driver rather than copy a voltage from a different board.

Because our red probe was connected through a metal screwdriver, careful contact mattered. Touching a nearby pin with the screwdriver could create a short circuit. This made the adjustment more delicate than simply turning a screw.

### Why the reading kept showing zero

One of the most frustrating parts was repeatedly getting a reading of zero. We kept trying to understand why the value would not change, and eventually found that one of the drivers we were using was broken. Changing to a working driver allowed us to continue. After about two classes of attempts, we finally got the motor running.

For us, the faulty driver was an important part of the problem. A zero reading by itself is not enough to identify a broken driver, though. Next time, we should check the meter's DC voltage setting, the power supply, the ground connection, and whether the probes are actually touching the correct points before deciding to replace a component.

The lesson was to test our assumptions one at a time. We had spent a long time expecting an adjustment to work on hardware that could not give us the reading we needed.

### Our first successful motor test

We ran one test program and successfully operated one stepper motor. The program gave us a way to test movement before combining it with distance sensing. Our hands-on work involved connecting the hardware, adjusting the driver, troubleshooting the zero reading, and testing the motor in class.

This is our current motor milestone: one motor has run with a test program. We still need to test repeatable movement and connect that movement to the sensor measurements before we have a working scanner.

### Connecting the Sharp sensor separately

We also worked on a Sharp infrared distance sensor marked **2Y0A21 F 62 A**. We connected its three wires to the Arduino as follows:

| Sensor wire | Arduino connection | Purpose |
| --- | --- | --- |
| Red | 5V | Sensor power |
| Black | GND | Ground reference |
| White | An analog input pin | Sensor output signal |

The ends of the sensor wires were still covered by insulation. We used scissors to carefully strip off enough insulation to expose the metal conductors. Then we inserted each exposed wire into the female end of a male-to-female jumper wire and secured the joint with electrical tape. We plugged the male ends into the Arduino connections listed above.

This let us connect the sensor for our prototype. It also showed us why the physical connections matter: tape holds the joint in place, but the metal conductors still need firm contact. For a more permanent version, we should use proper connectors or soldered, insulated joints so movement does not loosen the wires. Wire strippers would also give us more control than scissors.

For background on using and calibrating the distance sensor, we referred to [Colin's Sensor Prototype and Calibration journal](https://github.com/itsamecolin/itsamecolin.github.io/tree/main#sensor-prototype-and-calibration). It documents the same GP2Y0A21YK0F sensor, fitting a power regression to the data-sheet graph, and checking the resulting distance readings with a ruler. This gives us an approach to follow when we calibrate our own sensor after wiring it.

### How the infrared sensor measures distance

The sensor sends out infrared light, which reflects from an object and enters a receiver. It uses **triangulation**: as the object's distance changes, the reflected light reaches a different position on a position-sensitive detector inside the sensor. Internal electronics turn that information into an analog output voltage. It does not use the ultrasonic echo timing from our first prototype. The [Sharp GP2Y0A21YK0F data sheet](https://global.sharp/products/device/lineup/data/pdf/datasheet/gp2y0a21yk_e.pdf) describes this sensor family and specifies a measuring range of **10 to 80 cm**.

The Arduino's analog input reads the output signal. To use that signal for scanning, we will need to convert it into a distance and check the result against known measurements.

### What the distance graph tells us

![Sharp infrared sensor graphs showing output voltage against distance and inverse distance for white and gray paper](/assets/arduino-3d-scanner/sharp-distance-response.png)

*Sharp sensor response curves for white and gray paper. These are reference curves, not measurements collected by our group.*

In the upper graph, the output voltage generally decreases as distance increases through the 10–80 cm measuring range. The curve is not straight, so the same voltage change does not represent the same distance change everywhere. Below about 10 cm, the curve turns around, meaning a very close object can produce a voltage similar to a farther object. We should therefore keep objects within the specified measuring range.

The lower graph plots voltage against inverse distance, or 1/distance. This makes much of the useful range look closer to a straight line and helps explain why a simple linear voltage-to-distance conversion would not fit the upper graph well. The white-paper and gray-paper curves also remind us to check readings on different surfaces when we calibrate our own setup.

### Sensor orientation and surface boundaries

![Incorrect and correct Sharp sensor orientation relative to a boundary between different surface colors or materials](/assets/arduino-3d-scanner/sensor-surface-boundary-orientation.png)

*The first diagram shows how to orient the sensor when the target has a clear boundary between different colors or materials.*

The line across the target represents a boundary between surfaces that reflect light differently, such as a dark section beside a light section. Sharp recommends keeping this boundary **parallel to the line joining the centers of the infrared emitter and receiver**. This imaginary line between the sensor's two optical parts is the reference for the diagram. The correct arrangement reduces distance errors near the boundary. See [Sharp's application note, section 3-1](https://jp.sharp/products/device/doc/opto/gp2y0a_gp2y0d_series_appl_e.pdf).

This matters because triangulation depends on the position of the reflected light. Uneven reflection across a surface boundary can disturb the reading, even when both surface sections are at the same distance.

### Sensor orientation and object movement

![Incorrect and correct directions of target movement relative to the Sharp sensor's emitter-to-receiver line](/assets/arduino-3d-scanner/sensor-target-movement-direction.png)

*The second diagram shows the preferred direction for an object moving across the sensor's view.*

For a moving target, Sharp recommends that its movement be **perpendicular, or at 90 degrees, to the emitter-to-receiver line** to reduce measurement errors caused by movement. The arrows show direction relative to the sensor's orientation; they do not mean that every setup must move horizontally across a table. See [Sharp's application note, section 3-2](https://jp.sharp/products/device/doc/opto/gp2y0a_gp2y0d_series_appl_e.pdf).

For our scanner, these diagrams give us two things to check when designing the sensor mount: the orientation of surface boundaries and the direction the target moves through the sensing area. We plan to compare readings from a stationary target and a moving target at known distances before relying on the measurements for scanning.

### Reflection and next steps

Our biggest achievement so far is getting one stepper motor running after a failed driver and several frustrating attempts. We learned to check what voltage a driver is currently accepting and how to adjust its voltage limit. We also learned to separate the motor and sensor work so that we can understand each part before combining them.

Next, we plan to secure the sensor connections, record its readings at known distances between 10 and 80 cm, and compare repeated measurements. Then, assemble a connection of multiple stepper motors working simultaneously, and laser-cut or 3D-print mounts for the sensor and the motors.

### AI use

I used ChatGPT to generate the stepper motor test code. ChatGPT/Codex also helped turn my rough notes into journal paragraphs, improve the wording and organization, explain the circuit and sensor concepts using the linked references, and format and publish Entry 2 on GitHub. AI wrote the captions and explanations beneath every graph and image in Entry 2, including the distance-response graph, wiring diagrams, photos, and sensor-orientation diagrams. Our group supplied the project experiences, photos, diagrams, and reference links and carried out the wiring, current-limit adjustment, troubleshooting, and motor test.

## Entry 3: Developing the CAD design and scanner code

*December 13, 2026*

In Entry 2, we got one motor running and wired the infrared sensor separately. If the sensor reads 20 cm, which part of the object is 20 cm away?

We need to know where the sensor is, which way it points and how far the object has turned. We built a scanner and a rotating platform to control those movements.

### How the scanner moves

Our first design used a servo motor to sweep an ultrasonic sensor from side to side at one height. Imagine scanning a mug near its base. We could trace the bottom edge and miss the handle completely.

The new design uses three NEMA 17 stepper motors. These motors turn in small steps, so we can control how far each one moves.

- **Pan** turns the sensor left and right to scan one row across the object.
- **Tilt** points the sensor up or down so it can scan another row.
- **The turntable** rotates the object so the sensor can see another side.

The Arduino Uno controls the motors and reads our Sharp GP2Y0A21YK0F infrared sensor. The computer combines each distance with the three angles to place a dot in 3D space. Together, the dots show the object’s shape. We call this a **point cloud**.

### Designing the scanner in Onshape

We used Onshape to make a 3D model of the scanner. This is called computer-aided design, or CAD. Onshape’s coding language, FeatureScript, let us build shapes, join them and cut holes for screws and nuts.

When we changed a measurement, Onshape updated the parts that depended on it. Moving the motors closer together, for example, shortened the frame between them.

The base stays still. The upright frame turns left and right, carrying the upper motor. That motor tilts the arm holding the sensor. We added models of the electronics and motors to check the fit.

If the arm bends, the sensor could point in a different direction from the one the code expects. To stiffen the arm, we made its top beam deeper, thickened the sensor mount and added a triangular brace and a strip along the back.

Three small M2 screws hold the Arduino in place. A fourth post supports the corner near a connector that left little room for a screw head.

I wanted a shorter scanner with a wider base. Moving the motor centres from 95 mm apart to 70 mm apart cut 25 mm off the height, bringing it to about 260.5 mm. We widened the base to 180 × 180 mm and moved the Arduino to the opposite side. The board sits on 12 mm spacers so we can reach the plugs.

![Onshape model of the scanner with the Arduino mounted on the side](/assets/arduino-3d-scanner/entry-3/scanner-compact.jpg)

*In Revision J, the orange arm holds the sensor above the motors. The green board on the side is the Arduino.*

We set up the joints in Onshape to show how the parts move together. We checked whether the arm could tilt both ways without hitting the frame, then returned it to its starting position, called **HOME**.

### Using less material for the rotating platform

We designed the turntable in the same Onshape document using the same size of motor. To save plastic, we replaced the large round stand with an open frame and reduced the plate thickness to 3 mm.

![First Onshape design of the round stand and rotating plate](/assets/arduino-3d-scanner/entry-3/platform-first-design.jpg)

*Our first design had curved walls. In the final photo below, you can see the yellow posts and braces that replaced them.*

To make the frame steadier, we widened the X-shaped base to 160 mm. We used four posts, each 10 mm square, and added 8 mm diagonal braces to keep them from leaning sideways.

We also had to think about how to get the motor inside the frame. We left one side open so we could slide it in, lift it into place and screw it to the shelf.

The plate measures 150 mm across and turns on a smooth plastic ring made of PTFE. We left a small gap so the plate could turn without rubbing against the frame. We lowered the plate until its top was 193.5 mm above the table. The upright sensor’s centre is 236.5 mm above the table, a difference of 43 mm.

### Why the hole under the plate is D-shaped

The motor’s **shaft** is the metal rod that turns. It fits into the **hub**, a short cylinder under the plate. I asked to shorten the hub from 26.5 mm to 12 mm and use glue in place of a clamp.

A round shaft can slip inside a round hole. Our design gives both the shaft and the hole one flat side. When the shaft turns, the two flat sides press together and turn the plate. Glue helps keep the plate from lifting off.

We allowed a little extra space around the 5 mm shaft. The hole measures 5.2 mm across, with its flat side 2.1 mm from the centre. We planned to try the fit before adding glue.

### Getting the parts ready to print

We saved two STL files for printing, one for the frame and one for the plate and hub. We checked that each file described one connected shape with no gaps between the tiny triangles that make up its surface. We placed the frame on its feet and the plate upside down with the hub pointing up.

Bambu Studio estimated **5 hours 55 minutes** and about **213 g of PLA** plastic for the frame alone on my Bambu Lab P1S. That includes printer setup and printing the temporary supports. Printing the plate and removing the supports take extra time.

We chose a 0.4 mm nozzle, 0.28 mm Extra Draft layers and three walls. Inside, we used 15% gyroid infill, a curved pattern that saves plastic. Tree-shaped supports hold up sections that stick out while the printer builds them.

### How the Arduino controls three motors

Our Arduino program, or **sketch**, grew from a single motor test into ThreeMotorScanner V2. Each motor has its own A4988 driver. The Arduino sends instructions, and the driver uses a separate power supply to move the motor. As in Entry 2, the motor supply and the Arduino’s 5 V supply share a ground connection. Their positive wires stay separate. Each driver needs a current limit that matches its motor.

A pulse is a short electrical signal. Each pulse on the **STEP** pin tells the driver to move the motor one step. **DIR** sets the direction. All three drivers share the **ENABLE** signal. When the Arduino sets pin D8 to LOW, the drivers turn on.

| Signal | Arduino Uno pin |
| --- | --- |
| Sharp sensor output | A0 |
| Pan STEP / DIR | D2 / D3 |
| Tilt STEP / DIR | D4 / D5 |
| Plate STEP / DIR | D6 / D7 |
| Shared driver ENABLE | D8, active LOW |

The sketch converts the requested angles into pulse counts.

```text
target pulses = round(angle × pulses per revolution / 360)
```

At our default setting of 200 pulses per turn, a quarter turn (90°) takes 50 pulses. Splitting each step into 16 smaller steps raises the count to 3,200 per turn. The code and driver settings must match.

### How the sensor measures each point

The plate stays still as the sensor scans one row from left to right. The arm tilts, then scans back from right to left. This saves a trip back to the start. After all the rows, the plate turns and the process repeats.

At each point, the sketch waits 150 milliseconds for the movement to settle. It takes three readings from pin A0, 50 milliseconds apart, and averages them to smooth out small changes.

```cpp
float adc = sum / 3.0;
float voltage = adc * ADC_REFERENCE_V / 1023.0;
float distance = voltage > 0
  ? DISTANCE_K * powf(voltage, DISTANCE_EXPONENT)
  : -1;
```

The first line averages the readings. The Arduino’s analog-to-digital converter (ADC) turns the sensor’s voltage into a number from 0 to 1,023. The second line converts the average into volts. The remaining lines estimate distance using a formula based on the curved graph in Entry 2. A voltage of zero gives −1 to flag a bad reading.

The formula starts with 27.86 for `DISTANCE_K` and −1.15 for `DISTANCE_EXPONENT`. We can fine-tune these values with ruler measurements. The sketch marks distances outside 10–80 cm as `OUT_OF_RANGE`.

The Arduino sends the three angles, distance and average ADC reading over USB. Both devices communicate at 115200 baud.

[View the current Arduino sketch](https://github.com/MatthewMa11/MatthewMa11.github.io/blob/main/assets/arduino-3d-scanner/entry-3/ThreeMotorScanner.ino).

### Turning readings into a 3D view

Our website, Scanner Studio, uses Web Serial to read the USB data and Three.js to draw the dots. You can rotate the view to see the object from different angles.

To place each dot, the website works out where the sensor was and which way it was pointing. The sensor sits 7 cm above the joint where the arm tilts, so it moves in an arc as the arm turns. The program follows the sensor’s line of sight for the measured distance, then locates that spot relative to the centre of the plate.

Think back to the mug. If the plate turns 90°, the handle turns with it. The website rotates the new dots back by 90° around the centre of the plate. That way, the dots from both views line up on the same handle.

**Calibration** means adjusting the settings to match the real scanner. In our design, the centre of the plate is 25 cm in front of the scanner’s turning point. The upright sensor is **4.3 cm above the plate**. The website starts with an earlier plate height, so we need to enter the new height and check both distances on the actual setup.

We can adjust the sensor curve using two known distances, then check distances in between. Scanner Studio keeps the readings so we can redraw the dots after each change. The demo uses simulated readings. In a real scan, areas the sensor can’t see stay blank.

We can hide the plate and background, then choose what to save.

- **PLY** saves the visible 3D dots.
- **CSV** saves the original readings for a spreadsheet.
- **JSON** saves the whole session, including our settings and progress.

### Starting and stopping a scan

After connecting the Arduino, we line up the sensor and plate by hand and click **Set zero**. That gives all three motors a starting point. The Arduino then tracks each angle by counting the pulses it sends. It has no sensors to tell it if a motor misses a step, so the starting position matters.

**Stop** holds the motors where they are. **Return home** moves them back to zero. If the Arduino stops hearing from the browser for eight seconds, it also stops the scan.

All **24 software tests passed**, including checks that dots line up after the plate turns and saved readings reopen correctly. The sketch also compiled, meaning the computer turned our code into a program for the Uno. It used 9,396 bytes of program storage and 357 bytes of working memory for shared variables.

### Final product

![Our assembled scanner beside the yellow turntable with a blue object on top](/assets/arduino-3d-scanner/entry-3/final-product.jpg)

*On the left, a blue test object sits on the yellow turntable. On the right, the white arm holds the sensor above the motors. We mounted the electronics on the side.*

### Hardware testing

Our hardware testing went really well. After the driver burned out in Entry 2 and we spent about two classes getting one motor to run, it was encouraging to see the parts come together.

### Reflection and next steps

The biggest lesson for me was that a small design change can affect the code. Lowering the plate meant we needed to update the height in Scanner Studio. Otherwise, even a correct distance reading could put a dot at the wrong height.

Next, I want to scan the same object several times and compare the results with a ruler. That will tell us how close we get to its real size and how much the results change between scans.

[Open the saved Onshape scanner and platform assembly](https://cad.onshape.com/documents/73eb3c2c3d4ffcfd2e019c6a/v/22927e7e6b0fd6401f14e8e0/e/716f8a040d7abc4b4a435a54).

### AI use

I used ChatGPT/Codex to organize, write, format and publish this entry on GitHub, including the explanations and image captions. AI generated the Onshape FeatureScript, Arduino sketch and Scanner Studio website code. It also helped revise the designs, check the code and CAD models, prepare the print files and estimate print time. I asked for changes to save plastic, strengthen the base, lower the plate and shorten the hub. Our group assembled and tested the hardware.
