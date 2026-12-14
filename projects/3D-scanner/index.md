

# Building a DIY Arduino-Based 3D Scanner

Getting our motors to spin was only the first part of building a scanner. How could we get the platform to turn exactly once, take readings all the way around an object and come back to the same spot before the sensor moved up?

Sean, Wachi and I built this scanner in our robotics lab. You can [try our point-cloud viewer](https://upthechelsjd.github.io/projects/3D-scanner/scan-viewer.html#demo) or [jump to the final model](#our-final-model).

---

## How We Started

Our assignment was to build something with stepper motors. We wanted a project that would let us use Onshape, write Arduino code and actually build something with the parts we had in the lab.

Wachi had some inspiration after watching a YouTube video on the same concept. His idea was to build a machine that could measure a physical object from different angles and heights, eventually allowing us to reconstruct its shape as a digital 3D model. He wanted the **first motor** to rotate a circular platform holding the object. The platform would turn through **360 degrees so the sensor could collect measurements from different angles**. He then wanted the **second motor** to control the vertical movement of a Sharp infrared distance sensor. By moving the sensor up and down, we could measure different sections of the object.

In theory, combining these movements would allow us to collect enough measurements to begin reconstructing a three-dimensional model.

However, we quickly realized that designing the system was much easier than actually building it. Our first problem came up before we even connected a motor.

### Our Initial Design

```text
       Sharp IR Sensor
              |
       Vertical Movement
              |
        Stepper Motor 2

              +

      Rotating Platform
              |
       Stepper Motor 1
              |
       360° Rotation
```

## Our Original Plan: Using a Shaft

We initially took inspiration from existing DIY 3D scanners that used a threaded shaft to move a sensor vertically. That mechanism seemed relatively straightforward. A stepper motor would rotate a threaded lead screw, and a nut connected to the sensor carriage would travel along the screw. Two smooth guide rods would prevent the carriage from rotating or becoming unstable.

**Stepper Motor → Lead Screw → Moving Carriage → IR Sensor**

![](../../images/S1.png)

The picture above shows what we had in mind. Then we checked the parts in our robotics lab.

**We did not have a T8 lead screw or two smooth 8 mm guide rods.**

We did, however, have a long hexagonal metal rod that was approximately 6–7 mm thick.

At first, we wondered whether we could simply substitute this rod for the threaded shaft. After exploring how lead screws work, we realized that this would not be possible without modifying the mechanism. The hexagonal rod had no threads, meaning it could not move a nut up and down through rotation.

This was frustrating because it meant our original mechanical design would not work with the components we had. We decided to see if we could get the same movement with the belts we already had.

## Changing Our Design: From Shaft to Belt

After realizing that our original mechanism would not be practical, we began exploring how belts and pulleys could produce vertical movement. We wanted to achieve the same result as the lead screw system: moving the Sharp IR sensor up and down while keeping it stable.

Our revised concept used a timing belt driven by two stepper motors, one at the top and one at the bottom.

The motor would rotate a pulley at the bottom of the structure. The belt would run around this pulley and another pulley at the top, forming a continuous loop.

When the motor rotated, the belt would move. A carriage attached to one side of the belt would then travel vertically (we planned to design this in Onshape). The Sharp IR sensor would be secured to this carriage rather than directly attached to the belt.


### Our belt and pulley design

![](../../images/S2.png)

![](../../images/S3.png)

### Our first motor test

At this point we had only managed to get one motor running. We had miscalculated how the parts would fit together, so even getting one connection to work was really rewarding. Here is what we had before we added the top motor.

<video style="width:100%; max-width:700px;" controls>
  <source src="../../videos/S5.mp4" type="video/mp4">
</video>

### Getting both motors to move the belt

Sean, Wachi and I added a second stepper motor at the top of the frame. If you look closely in the video, you can see a pulley on each motor and one belt running around both of them. We connected the two motors to the X and Z outputs of our CNC shield. Every time we wanted to raise the sensor, we sent both motors a step at the same time.

<video style="width:100%; max-width:700px;" controls>
  <source src="../../videos/scanner-two-motor-belt.mp4" type="video/mp4">
</video>

We still had to figure out how to attach the Sharp infrared sensor. Remember the carriage I mentioned earlier? We were going to design a custom attachment in Onshape and 3D print it. In the end, we used hot glue. It was so much easier, and we could test whether the sensor stayed pointed at the platform as the belt moved up and down right away.

---

## Designing the Rotating Platform in Onshape

While working on the vertical mechanism, we also spent a significant amount of time developing the rotating platform. This part was especially important because the object needs to remain stable while the motor rotates it through 360 degrees.

We originally thought that creating a circular platform would be one of the easiest parts of the project.

However, the connection between the platform and the stepper motor turned out to be much more complicated than we expected. The plate would bend or come loose, so we went back into Onshape and increased the radius a little each time we made another prototype.

![](../../images/S4.png)

### Why the plate is still giving us trouble

The picture above shows one of our designs on the stepper motor. We made several versions of the circular plate, and to this day we still have trouble getting the fit just right. If the centre hole is too tight, it's hard to push the plate onto the shaft and get it to sit flat. If it's too loose, the plate can wobble or slip as it spins.

This matters a lot more for a scanner than I originally thought. Imagine putting a perfectly round cylinder in the middle of the plate. The sensor should read the same distance all the way around. If the plate wobbles, the cylinder moves closer to and farther away from the sensor. Our website would plot those changes as bumps on the cylinder.

### Wiring the first prototype

Wachi and I spent a lot of time figuring out the wiring with a multimeter. Our motors had red, green, blue and black wires. The important part was working out which two wires belonged to each coil and connecting each pair to the right driver outputs. Here are the motors running after we sorted that out.

<video style="width:100%; max-width:700px;" controls>
  <source src="../../videos/S6.mp4" type="video/mp4">
</video>

## What we used

| Component | What it did in our scanner |
|---|---|
| Arduino Uno R3 and CNC Shield V3 | Read the sensor and controlled three stepper motors through their drivers |
| Y motor and circular plate | Turned the object in front of the sensor |
| X and Z motors, pulleys and timing belt | Moved the sensor up and down together |
| Sharp GP2Y0A21YK0F infrared sensor | Estimated the distance to the object's surface |
| Hexagonal rod | A possible guide we considered for the carriage |
| Custom CAD parts, frame and base | Held the platform and belt assembly in place |
| Hot glue | Attached the sensor to the belt assembly |

### Robotics Lab

A huge thanks to Dr. Dzula for opening the robotics lab for us! We got to use the laser cutter and found everything from M3 and M4 screws to metal brackets, belts, long hexagonal rods and the hot glue gun we ended up using for the sensor.

**Our early prototype**

![](../../images/S7.png)

---

## From spinning motors to scanning an object

### Our first Arduino program

Our first sketch had two timers. We set `fastSpeed` to 5,000 microseconds for X and `slowSpeed` to 20,000 for Y. The motors kept spinning as long as the program ran. We could see that both worked, but the Arduino had no idea when the plate had made one full turn.

<details markdown="1">
<summary>See our original two-motor test code</summary>

```cpp
const int stepX = 2;
const int dirX = 5;

const int stepY = 3;
const int dirY = 6;

const int enablePin = 8;

// Smaller interval = faster rotation
const unsigned long fastSpeed = 5000;
const unsigned long slowSpeed = 20000;

unsigned long lastStepX = 0;
unsigned long lastStepY = 0;

void setup() {
  pinMode(stepX, OUTPUT);
  pinMode(dirX, OUTPUT);

  pinMode(stepY, OUTPUT);
  pinMode(dirY, OUTPUT);

  pinMode(enablePin, OUTPUT);

  digitalWrite(dirX, HIGH);
  digitalWrite(dirY, HIGH);

  digitalWrite(enablePin, LOW);
}

void loop() {
  unsigned long currentTime = micros();

  // Motor 1: Fast rotation
  if (currentTime - lastStepX >= fastSpeed) {
    lastStepX = currentTime;

    digitalWrite(stepX, HIGH);
    delayMicroseconds(5);
    digitalWrite(stepX, LOW);
  }

  // Motor 2: Slow rotation
  if (currentTime - lastStepY >= slowSpeed) {
    lastStepY = currentTime;

    digitalWrite(stepY, HIGH);
    delayMicroseconds(5);
    digitalWrite(stepY, LOW);
  }
}
```

</details>

### Testing one thing at a time

We added a third motor and plugged our Sharp sensor into A4. In [our December 7 sketch, Finalone.ino](https://github.com/UpTheChelsJD/UpTheChelsJD.github.io/blob/main/projects/3D-scanner/Finalone.ino), lines 40–51 assign the pins. Lines 161–177 pulse X and Z together for the belt or Y alone for the platform.

At first, the sensor kept giving us `1023`, the highest raw value the Arduino could report. We switched sensors and finally saw the values change when we moved an object. One reading in the Serial Monitor was `311`, or about 1.52 volts. That gave us an estimated distance of roughly 17 cm. I found it much easier to figure out what was wrong once we could test the sensor without having all three motors running.

We set the Serial Monitor to **115200 baud** on line 395. Lines 424–489 let us type one letter at a time.

| Command | What we could test |
|---|---|
| `t` | Switch live distance readings on or off |
| `r` | Turn the platform once without lifting the sensor |
| `u` | Move both belt motors up by one increment |
| `s` | Start the whole scan |
| `q` | Stop and hold the motors in place |

### What counted as a full turn?

In one of our early tests the platform only made it about a quarter of the way around. We needed it to come back to where it started **before** we moved the sensor up. Otherwise we would have part of the object at one height and the rest at another.

We tried different step counts, including 200 and 600 in earlier versions. We used `r` to check the actual movement of the plate. On our setup, **202 steps gave us one full turn**. That became line 58 of our sketch.

```cpp
const long Y_STEPS_PER_REV = 202;
```

There was one more detail. We took our first reading at 0°, so taking another one at 360° would put us back at the first point. Lines 277–295 calculate where to take each reading. Lines 298–304 then move the remaining `Y_STEPS_PER_REV - yPosition` steps to finish the circle before the lift.

### Slowing down and taking more readings

We wanted the sensor to have more time to read the surface. We split the old `STEP_INTERVAL_US` setting into two so we could slow down the platform and keep the belt moving at its original speed. We also changed how many times the Arduino asked for a reading.

| Line in Finalone.ino | Setting | How it changed |
|---|---|---|
| 61 | `POINTS_PER_REV` | 100 readings per turn to 400 |
| 64 | `NUM_LAYERS` | 5 layers in an early test, then 10, then 15 |
| 68 | `LIFT_STEPS_PER_LAYER` | Reduced from 10 to 5 steps for closer layers |
| 78 | `Y_STEP_INTERVAL_US` | 10,000 to 30,000 microseconds between platform steps |
| 81 | `LIFT_STEP_INTERVAL_US` | Kept at 10,000 microseconds for the belt |
| 84 | `SENSOR_SETTLE_MS` | A 60 millisecond pause before each reading |

We were aiming for 30 milliseconds between steps. One detail to check on the Uno is line 179. It calls `delayMicroseconds(interval - 5)`, and 29,995 is above the [documented range for an accurate delay](https://docs.arduino.cc/language-reference/en/functions/time/delayMicroseconds/). We would need to time an actual turn to see exactly how much it slowed down.

Lines 195–226 wait for the sensor, average five raw samples and convert the voltage to an estimated distance. We mark distances outside 10–80 cm with `-1` so the website can skip them.

I originally thought that multiplying the readings by four would give us four times as many angles. The catch is that we still only have 202 motor positions in a circle. With 400 readings, we sometimes measure the same spot twice. The code uses the motor position to calculate the angle, so those readings go in the same direction on the graph.

### Why 15 layers only needed 14 lifts

In our ten-layer version, the belt moved up even after the last scan. We were already at the first height when we started, so there was no reason to go up again after the last ring. We added this condition on line 311.

```cpp
if (layer < NUM_LAYERS - 1) {
```

Now the program takes a ring of readings, finishes the turn and raises the sensor five steps only if there is another ring to scan. A complete run asks for **15 × 400 = 6,000 readings**. After 14 lifts of five steps each, lines 342–351 reverse the belt and send it back down 70 steps. We count steps to get back to the start, so if the belt slips, the Arduino can't tell.

## How we plotted the points

We made a website called **Sharp Scan Viewer** to see what all those numbers looked like together. The Arduino sends the layer, angle, number of lift steps, raw reading, voltage and estimated distance. We can load the saved readings as a CSV file or connect the Arduino directly to the website over USB.

The part that took me a while to understand was that the sensor measures the gap between itself and the object. To draw a point, we need the distance from the **centre of the platform** to the surface.

Imagine the sensor is 30 cm from the centre and reads 22 cm. That puts the surface 8 cm from the centre. After 101 of our 202 steps, the platform has turned 180°, so the point goes 8 cm to the left of the centre in our graph.

```text
angle  = 360° × platform steps / 202
radius = distance to centre − sensor reading
x      = radius × cos(angle)
y      = radius × sin(angle)
z      = lift steps × height per step
```

The viewer converts the angle to radians and all the lengths to millimetres. If we use the same height for every turn, all the rings end up on top of each other. That's why we record the lift steps along with each distance and need to measure how far the belt travels per step.

### Try our website

Drag the points to turn the shape. Looking straight down shows how the readings form a ring. Turn it sideways to see the spaces between layers. This example uses a simulated vase so you can try the website without our scanner.

<iframe src="./scan-viewer.html#preview" title="Interactive simulated vase in our Sharp Scan Viewer" loading="lazy" style="width:100%;height:440px;border:0;border-radius:12px;"></iframe>

[Open the full Sharp Scan Viewer](https://upthechelsjd.github.io/projects/3D-scanner/scan-viewer.html#demo)

## Our final model

Here is our assembled scanner with a metal bracket on the orange plate. You can see the sensor facing the plate from the vertical belt behind it.

<video style="width:100%; max-width:700px;" controls>
  <source src="../../videos/scanner-final-model.mp4" type="video/mp4">
</video>

![](../../images/scanner-and-point-cloud.png)

*Our setup in the robotics lab. The blue object is on the turntable on the left, the sensor is in the middle, and the laptop on the right shows the rings of points in our viewer.*

---

## AI Usage and Our Own Contributions

To be honest, we used ChatGPT throughout parts of our project as a resource for learning about mechanical design and exploring possible solutions. **We want to be transparent about its role.**

ChatGPT helped us understand how different vertical movement mechanisms work, including lead screws, linear guide rods, timing belts, pulleys, and moving carriages. It also provided conceptual diagrams and explanations that inspired some of our structural ideas.

However, there is a significant difference between receiving an idea and implementing it in a physical machine. The practical development of the project was carried out by our team, and the whole mechanical side was done by my friends and I. We were responsible for designing and repeatedly modifying our CAD models, experimenting with motor configurations, connecting the Arduino and motors, developing and testing the Arduino code, and debugging the system. It was tedious but rewarding alas.

**Overall, AI supported our understanding and brainstorming, while the hands-on design, programming, fabrication, troubleshooting, and engineering decisions were completed by our team.**

---

## Final Thoughts at this Juncture of Time

Looking back at our work so far, this project has been more complicated than we expected. We had thought of the task being simple, but it clearly isn't that easy! We will work harder for the final week and push for a good result!

[← Back to All Projects](../../)

