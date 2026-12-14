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

*Documented 13 December 2026. This entry records the design and software development after Entry 2, including the current saved CAD model and print preparation.*

In Entry 2, we had operated one stepper motor and worked on the infrared sensor separately. The next challenge was to give those parts a structure and a coordinated scanning process. The project now has an Onshape scanner assembly, a separate rotating platform in the same document, Arduino code for three motors, and a browser interface called Scanner Studio. Hardware testing has also gone well, adding a practical milestone to the CAD and software development.

### Planning the three movements

The design uses two NEMA 17 motors to aim the sensor and a third to turn the object. Pan changes the sensor's horizontal direction, tilt changes its vertical direction, and the rotating plate exposes different sides of the object. The Arduino controls the three A4988 drivers and reads the Sharp GP2Y0A21YK0F sensor. The computer combines each distance with the motor angles to calculate a point in space.

This was a change from my original servo and ultrasonic prototype. A single sweep could describe one plane, but scanning at several heights and object rotations gives us a way to collect a three-dimensional point cloud. The CAD and code therefore had to describe the same three axes.

### Developing the scanner in Onshape

The scanner was built as a parametric Onshape model using FeatureScript, Onshape's scripting language for creating CAD features. Dimensions such as the base width, motor spacing and shaft clearance are parameters. The source creates solids, joins structural sections, cuts holes and nut pockets, and adds mate connectors. Changing a parameter lets related geometry move together instead of rebuilding every part individually.

The scanner has three main custom parts: the fixed base, the pan structure carrying the upper motor, and the tilting sensor carrier. Reference models represent the purchased motors, sensor, Arduino and other hardware. Revolute mates describe pan and tilt, while rigid groups keep parts together where they should move as one assembly.

Several revisions addressed strength and access. The sensor carrier gained a deeper beam, a thicker mounting plate, a triangular brace and a rear reinforcing spine. This was intended to reduce bending while keeping the sensor position and connector opening. The Arduino mounts were also revised around the board's connector clearances. The current arrangement uses three M2 screws and a fourth plain locating support near the crowded ICSP connector.

I then asked for a shorter scanner, a slightly larger base and the Arduino on the opposite side. Motor spacing changed from 95 to 70 mm, reducing the nominal overall height by 25 mm to about 260.5 mm. The base became 180 × 180 mm. Moving the Arduino to the outside face and providing 12 mm standoffs kept it accessible within the more compact layout.

![Onshape view of the compact scanner with the reinforced sensor carrier and Arduino mounted on the outside face](/assets/arduino-3d-scanner/entry-3/scanner-compact.jpg)

*The saved Revision J scanner assembly. The orange carrier holds the sensor above the motors, while the larger base and reinforced upright support the moving structure. This is a CAD view, not a photograph of a finished print.*

The development records include regeneration and connected-solid checks, clearance checks through the tilt range, and assembly checks at the motion limits before restoring HOME. These helped identify clashes in the model. They do not establish the strength or accuracy of the printed scanner.

### Making the rotating platform use less material

I requested a rotating platform in the same Onshape document, using the same nominal NEMA 17 motor dimensions. The first version had a large cylindrical pedestal. After seeing it, I asked for a simpler design using less material. The pedestal became an open frame with posts, diagonal braces and an X-shaped foot, and the plate thickness was reduced to 3 mm.

I also asked for a stronger base. The revised frame has a 160 mm footprint, 10 mm square posts, 8 mm braces and wider feet. An open side bay lets the motor slide into the frame before being raised into its mounting position. This matters because a motor that fits inside the finished CAD model still needs a practical route for installation.

![Earlier Onshape rotating-platform design with a circular plate above a cylindrical pedestal](/assets/arduino-3d-scanner/entry-3/platform-first-design.jpg)

*The first platform design, before the request to use less material. Its cylindrical pedestal was later replaced by the reinforced open frame described above. This earlier CAD image records the starting point; the saved assembly linked below contains the current design.*

The platform was lowered in several steps after my requests. Its current plate top is 193.5 mm above the table, which is 43 mm below the upright sensor's CAD centre at 236.5 mm. The plate is 150 mm in diameter. A PTFE thrust ring supports it from below, and the model includes clearance between the fixed frame and rotating part.

### Shortening the hub and making the hole D-shaped

I asked to shorten the cylinder underneath the plate so I could glue it to the motor shaft. The hub was reduced from 26.5 to 12 mm, and the earlier hub clamp hardware was removed. I also asked for the socket to match the shaft's D shape so the plate would turn with it.

The socket has a circular section with one flat side. Against a matching D shaft, that flat provides a mechanical surface for transmitting rotation. The adhesive is intended to retain the hub on the shaft. The nominal socket is 5.2 mm across its circular diameter, with its flat 2.1 mm from the centre, around a modeled 5 mm shaft. The intended assembly process includes checking the real motor and printed fit with a dry fit before bonding.

The reinforced frame and plate/hub were exported as separate STL files in millimetres. The frame is oriented with its feet on the print bed; the plate is oriented with its flat top on the bed and the hub pointing upward. Mesh checks found one closed, connected shell for each part.

For my Bambu Lab P1S, Bambu Studio estimated **5 hours 55 minutes** and about **213 g of PLA** for the support frame alone, including printer preparation. That slice used a 0.4 mm nozzle, 0.28 mm Extra Draft layers, 3 walls, 15% gyroid infill and automatic tree supports. It is an estimate, not a recorded print result, and excludes the separate plate and support removal.

### Developing the Arduino code beyond a motor test

The current sketch, ThreeMotorScanner V2, coordinates pan, tilt and plate motion instead of repeatedly turning one motor. The pin assignments are:

| Signal | Arduino Uno pin |
| --- | --- |
| Sharp sensor output | A0 |
| Pan STEP / DIR | D2 / D3 |
| Tilt STEP / DIR | D4 / D5 |
| Plate STEP / DIR | D6 / D7 |
| Shared driver ENABLE | D8, active LOW |

Each motor still needs its own driver. The earlier separation between motor power and 5 V logic, common ground and correctly set driver current limits remains relevant.

The code converts a requested angle into a pulse count using:

```text
target pulses = round(angle × pulses per revolution / 360)
```

The default is 200 pulses per revolution for a 200-step motor in full-step direct drive. That value must match the actual motor and driver microstep settings; a 200-step motor at 1/16 microstepping would need 3,200 pulses per revolution. The code reports angles calculated from the pulses sent. Without encoders, it cannot detect missed steps.

At each plate position, the sensor scans several tilt levels. Pan sweeps alternate direction between rows to reduce unnecessary return movement. Before measuring, the code waits 150 ms for settling, then averages three analog readings with 50 ms between them. Its initial distance conversion is a power curve:

```cpp
float adc = sum / 3.0;
float voltage = adc * ADC_REFERENCE_V / 1023.0;
float distance = voltage > 0
  ? DISTANCE_K * powf(voltage, DISTANCE_EXPONENT)
  : -1;
```

The starting constants are 27.86 and −1.15. They are an approximation to calibrate against known distances, not a measured calibration of our sensor. Readings outside 10–80 cm are marked OUT_OF_RANGE. Every measurement is sent at 115200 baud as plate angle, pan angle, tilt angle, distance and raw ADC value.

[View the current Arduino sketch](https://github.com/MatthewMa11/MatthewMa11.github.io/blob/main/assets/arduino-3d-scanner/entry-3/ThreeMotorScanner.ino).

### Turning readings into a 3D view

Scanner Studio uses Web Serial to receive the Arduino data over USB and Three.js to display an orbitable point cloud. It provides connection, scan, stop, calibration and export controls. Raw readings are retained so changing calibration can recalculate the displayed points.

The geometry calculation has three important steps. First, it rotates both the sensor's measurement direction and its offset from the tilt axis. The sensor is mounted above that axis, so its starting position also moves when it tilts. Second, it adds the measured distance along that direction and translates the result relative to the plate axis. Third, it applies the opposite of the plate rotation. This brings readings from different object orientations into the same object coordinates rather than leaving them spread around the turntable.

The current CAD places the plate axis 25 cm forward of the scanner's pan axis and the sensor 7 cm above the tilt axis. After the latest platform lowering, the upright sensor is **4.3 cm above the plate**. That value needs to be applied in the website's calibration; the original software defaults describe an earlier plate height. The exact optical measurement origin and physical mounting dimensions should be checked on the assembled scanner when recording calibration.

The interface can fit a sensor power curve from two known distances and their ADC readings, with further ruler checks needed between those points. It can crop the plate and background, export the visible points as PLY, preserve raw readings as CSV, and save a JSON session with calibration and progress. Its demo uses explicitly labelled synthetic data. A demo point cloud is not evidence of a successful physical scan, and the viewer does not create a closed solid mesh from missing surfaces.

### Adding zeroing, stop handling and checks

The system has no home switches or encoders, so the axes must be physically aligned and their current position declared as zero after connection. Set zero records that position; it does not find HOME automatically. Stop is checked during stepping and sensor waits, retains the current counters and holding torque, and does not trigger an automatic return. A separate Return home command moves to the recorded zero. Losing the browser heartbeat for eight seconds also requests a stop.

The existing browser-code tests were rerun while documenting this entry: **24 tests passed**. They cover geometry, inverse plate rotation, calibration, invalid readings, serial parsing, stopping and data export/import. The current Arduino sketch also compiled for an Uno, using 9,396 bytes of program storage and 357 bytes of global RAM. Alongside these software and CAD checks, the hardware testing went really well.

### Final product

![Our completed 3D scanner with its yellow printed frame, rotating platform holding a blue object, white sensor carrier, and side-mounted control electronics](/assets/arduino-3d-scanner/entry-3/final-product.jpg)

*Our final assembled 3D scanner and rotating platform. The photo shows the printed frame, motor mounts, sensor carrier, control electronics and wiring, with a blue object on the plate for testing.*

### Hardware testing

The hardware testing went really well. This was an encouraging result after the earlier driver failure, troubleshooting, and revisions to the CAD and code.

### Reflection and next steps

This stage showed me how closely the CAD and code depend on each other. Lowering the platform changes the calibration needed to place points correctly. A D-shaped socket connects motor rotation to plate rotation, while pulse settings connect code angles to actual motor movement. Reducing material also required thinking about bracing, motor access and print supports.

After the positive hardware testing, my next step is to document repeated tests and compare sensor readings with ruler measurements. Scanning a simple object of known dimensions will help quantify the scanner's accuracy and repeatability.

[Open the saved Onshape scanner and platform assembly](https://cad.onshape.com/documents/73eb3c2c3d4ffcfd2e019c6a/v/22927e7e6b0fd6401f14e8e0/e/716f8a040d7abc4b4a435a54).

### AI use

I am using ChatGPT/Codex to organize and format this documentation. AI generated the code for the Arduino sketch, Scanner Studio website and Onshape CAD model (FeatureScript). It also helped revise the code, explain the geometry and sensor calculations, run software and CAD checks, prepare STL exports and the print-time estimate, and publish Entry 3 on GitHub. AI also wrote this entry's explanations and the captions beneath every image. I supplied the design requests and revisions, including reducing material, strengthening the base, lowering the plate and shortening the D-shaped glue hub. The CAD and code are substantially AI-assisted; automated checks and CAD images do not replace our physical assembly, calibration and testing.
