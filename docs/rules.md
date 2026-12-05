# SportsBall rules + Final Project assignment

Copied from two PDFs in Downloads: **SportsBall_Rules_2026A_v3** (newest copy, Nov 21) and **Final Project Assignment 2026C**.
The rules are marked *draft, subject to change*. **Amendments are posted in one Ed Discussion post: check it.**
If anything here disagrees with the PDF or Ed, they win.

Quick links: [Game](#game-summary) · [Robot rules](#robot-rules-r1r21) · [Stamina](#stamina-and-tackling-r27r34) ·
[Goals + beacon](#goals-g1g7) · [Field](#field-measurements) · [Grading](#final-project-grading) ·
[Performance points](#required-functional-performance-50) · [Report](#final-report-40)

---

## What matters most for the code

| Rule | What the code must do | Where |
|---|---|---|
| R3, R34 | Report WiFi packets to the Top Hat over I2C at **2 Hz**, read stamina back | `tophat.cpp` (`periodMs = 500`) |
| R4, R34 | **Must not move at 0 stamina** (benched 15 s) | `main.cpp`: `if (!tophat.alive()) drive.stop()` |
| R31 | **Every WiFi packet to the robot = −1 stamina** and marks it exposed | every web handler calls `tophat.countPacket()` |
| R28 | Shielded only after **3 s with no wireless commands** while autonomous | phone page sends only when something changes |
| R26 | Autonomous period: program started at the start, **no commands during it** | |
| G9 | Beacon: **662 Hz = ramp-top goal live, 25 Hz = elevated (low) goal live** | `beacon.cpp` |
| R34 | Outgoing messages from the robot are free but **max 10 Hz** | |
| R21 | Never emit IR that mimics the beacon | |

---

## Game summary

Two teams of robots collect cubes from a contested center and deliver them to goals on the **opponent's** end of the field.

- **Two goal types:** an elevated **low goal** (lift or scoop a cube in) and a **high goal**: a push-in basket at the top of a
  ramp (climb the ramp, or lift very high). Only one type is **live** at a time and worth full points.
- An **IR beacon** broadcasts which goal type is live using a coded frequency your robot must detect.
- Robots can navigate the center obstacles, **move the beacon** toward their side for a stronger signal, or **tackle**
  other robots by hitting their whisker switch (flag-football style).
- Teams start at the back wall of their side.
- **30 s autonomous period**, then a **2.5 min match** where you may send WiFi packets. Each packet costs stamina.
- A robot running autonomously is **shielded** (can't be tackled).
- Out of stamina or tackled → **benched**: immobilized 15 s, returned to your side, then rejoins with full stamina.

**Match:** 3 minutes total including the 30 s autonomous period (subject to change). Highest score wins.
**Tiebreaker:** cubes delivered to live-type goals; still tied → extra time.

**Teams:** 3 robots per metateam (3v3). Metateams are formed by a serpentine draft in the bracket stage. Each match has a
red and a blue metateam; every team plays both sides over the competition.

## Robots

Allowed physical capabilities:
- Moving around the field.
- Acquiring cubes by scooping, lifting, caging, gripping, or pushing.
- Delivering cubes into a goal (lift/scoop into the elevated goal, or push into the ramp-top slot).
- Climbing the ramp, including while carrying a cube.
- Pushing the movable IR beacon and other field elements.
- Tackling an opponent by triggering their whisker switch.

One virtual attribute: **stamina points (SP)**. The robot must report its WiFi (and/or Bluetooth) usage at **2 Hz** to the
supplied Top Hat over I2C. The Top Hat tracks stamina, sends it wirelessly to the central controller, and back to the robot over I2C.

## Robot rules (R1–R21)

**Minimum requirements.** The robot must:
- **R1.** Be WiFi or autonomously controlled.
- **R2.** Include mounting points for the Top Hat with LED ring and whisker switch. The Top Hat board must be easy to reach
  (the teaching team may need its switches or to reflash it).
- **R3.** Communicate with the Top Hat over I2C to receive stamina status.
- **R4.** Stop when stamina is depleted. Commands sent at 0 SP must not make the robot move.
- **R5.** Have a mechanism for acquiring cubes. A passive scoop, lift, open front cage, or pusher is fine. To score at the
  elevated goal the robot must raise a cube to the goal opening; a pure floor-level pusher can only score at the ramp-top slot.

**Constraints.** The robot must:
- **R6.** Fit within a **10" × 8" plan view** at the start of the match. *(Newest version adds: robots may expand beyond
  10" × 8" after the match starts.)*
- **R7.** Use microcontroller(s) for core functionality.
- **R8.** Cost at most **$50 per person**. Doesn't include parts given in Labs 0–4 or from the GM lab ministore. *Does*
  include parts you already own; the teaching team may buy the part at the listed price, so list fair market value.
- **R9.** Keep the whisker switch mounted vertically, its top **8" from the ground**, at all times.
- **R10.** Keep the top **2" of the whisker** accessible from 180° at all times.
- **R11.** Nothing above **7"**, except a lift or scoop in active operation. Lifts/scoops must collapse to 7" so the whisker
  is the highest point and its top 1" is exposed.
- **R12.** Mount the LED ring flat on the top plane, facing up so it's visible from overhead. Partly covered is OK; mostly visible.
- **R13.** Attach and detach the Top Hat within **60 s**. Top Hats are returned at the end of the competition.
- **R14.** Have space for the provided **Miady USB battery pack** that powers the Top Hat.
- **R15.** Not modify the whisker switches.
- **R16.** Not damage or permanently modify other robots, the field, the beacon, or the cubes.
- **R17.** Not be designed to crush, puncture, or pierce cubes (damaged cubes are replaced at the team's expense).
- **R18.** Not be designed to flip robots. If a robot is flipped, its driver stops all motion and a judge reorients it.
- **R19.** No liquids, flames, combustion, or anything potentially dangerous.
- **R20.** If the robot can become multiple pieces, the team must be able to clean up within **20 s**.
- **R21.** Must not emit an IR frequency intended to mimic the beacon.

## Abilities (R22–R26)

- **R22.** Score points by delivering cubes to a goal.
- **R23.** Tackle **exposed** opponents by triggering their whisker switch. Flag-football style: it counts by triggering the
  whisker, not by ramming. Excessive force draws a foul.
- **R24.** Gripping a robot is allowed. Protect your circuitry and wires from opponents.
- **R25.** Push the movable IR beacon. Its position changes the signal strength every robot gets; it helps to move it near your goals.
- **R26.** The first part of the match is **autonomous**. The autonomous program must be started at the start of the
  autonomous period; **no commands may be sent during it**.

## Stamina and tackling (R27–R34)

*(R31–R34 are misnumbered in the PDF; text below is as written.)*
- **R27.** Robots start with **100 SP**.
- **R28.** A robot is **exposed** while controlled over WiFi (or Bluetooth), and **shielded** once it has run autonomously
  with **no wireless commands for at least 3 s**. Only exposed robots can be tackled.
- **R29.** Tackling = triggering an exposed opponent's whisker. Each trigger sets that robot's stamina to **0 SP**.
- **R30.** Shielded (autonomous) robots can't be tackled and lose no stamina from whisker triggers.
- **R31.** Each WiFi (or Bluetooth) packet sent to your robot costs **1 SP** and marks it exposed.
- **R34.** Report the number of WiFi packets received in each period to the Top Hat over I2C at **2 Hz**; the Top Hat
  updates stamina and sends it back. A robot that fails to report at 2 Hz is **exposed**.
- At **0 SP** the robot is **benched for 15 s** and must not move. Then stamina is restored and it may rejoin. A robot
  that doesn't stop when benched is held for another 15 s.
- Outgoing WiFi messages from your robot cost no stamina but are limited to **10 Hz**.

## Mounting the Top Hat

The Top Hat = whisker switch + LED ring + PCB + battery pack.

| Part | Mounting |
|---|---|
| LED ring | square hole pattern, **3.15"** sides, **4-40** screws |
| Whisker switch | rectangular hole pattern **21 mm × 56 mm**, **10-32** screws |
| PCB | holes in a **2.0" × 2.04"** pattern; board is **2.4"** square. Mount where it can't be damaged but its **DIP switches stay reachable** (toggled on competition day). Leave **≥ 1"** vertical clearance for the ESP32 and switch access. |
| Battery | Miady USB pack, stored where it's easy to remove for recharging |

More dimensions: Canvas → Files → Final Project Support Files.

**LED ring meaning** (you don't program it): red/blue LEDs = team color. Stamina ring **green = exposed**, **team color =
shielded**. Benched → yellow LEDs show the time left.

## Field of play

Each end is a team home base (red / blue) with an ascending ramp toward midfield. At the top of each ramp are push-in
scoring bins; an elevated scoring goal is at each end. The bins overhang the field (subject to change), so a tall enough
lift could score without climbing. Cubes spawn in the center, which also has obstacles that **change every match**.

## Goals (G1–G7)

- **G1.** The field is mirrored. Each end has an elevated low goal and a ramp-top high goal (4 goals total). You start on
  your side and **score in the goals on the opposite side** (you start in defensive positions).
- **G2.** **Low goal:** opening about **2.5" off the floor**, about **5" wide** (twice a cube). Lift or scoop the cube up to it.
- **G3.** The area around the low goal is the **goal box, 25" × 10"**. Defenders may not stay in their own goal box more
  than **5 s**, with a **10 s cooldown**.
- **G4.** **Ramp goal:** a basket at the top of the ramp. Push a cube straight in, no lifting needed. The baskets also
  overhang the center field and could be reached by a tall lift.
- **G5.** Exactly one goal type is live at any moment (elevated or ramp-top), signaled by the beacon; it changes during the game.
- **G6.** Live-type goal = **5 points** per cube. Inactive-type goal = **1 point** per cube.
- **G7.** The live type applies to both ends at once.

## IR beacon (G8–G11)

- **G8.** A movable beacon: heavy, low-profile cylinder (**6" diameter, 4" tall**) with IR emitters around the edge at
  **3.75" high**. It's the only signal of which goal is live.
- **G9.** Two frequencies, e.g. **662 Hz = ramp-top goals live**, **25 Hz = elevated goals live**. Robots must use onboard
  photodetection and signal conditioning (Lab 2) to tell them apart.
- **G10.** Robots may push the beacon; its position changes signal strength (strategic).
- **G11.** Don't intentionally damage, modify, or lift the beacon off the field.

## Cubes (G12–G16)

- **G12.** Foam, rounded-corner cubes, about **2"** per side.
- **G13.** About **12 cubes** start at random spawn points in the center. You may start the match with **one cube in your
  robot** for autonomous scoring.
- **G14.** A robot may possess **at most 4 cubes**. Possession = supporting, pushing, carrying, corralling, or manipulating
  a cube so it moves with the robot or its motion is intentionally changed by the robot.
- **G15.** Refs respawn cubes as the supply runs low.
- **G16.** Cubes must not be damaged, crushed, punctured, or removed from the field.

## Field measurements

![Field measurements](field.png)

| Item | Size |
|---|---|
| Field | **144" × 60"** (365.7 × 152.4 cm); red side left, blue side right |
| Ramp (along the top wall) | 37.5" long × 19.5" deep, starting 16.5" from the end wall; labeled 36" span at top center |
| Goal box (in front of low goal) | 25" × 10", 10" from the side wall |
| Heights (side view) | ramp top 8.5" (21.6 cm); 3.5" (8.9 cm) step at the low end |
| Obstacles | about 3" × 3" (7.6 cm) |
| Cube | 2" × 2" × 2" (5.1 cm) |
| Low goal | 5" wide × 2.5" tall (12.7 × 6.35 cm) |
| High goal | 5" × 5" × 2" deep (12.7 × 12.7 × 5.1 cm) |
| Beacon | 6" diameter, 4" tall (15.2 × 10.2 cm) |

*(Numbers read off the drawing on the PDF's last page; check the image above if one looks off.)*

## Competition days

At least one team member must attend; the final report asks about your competition performance. Strong playoff
performance earns up to **2%** extra credit on the final project.
- **Day 1:** quasi round-robin group stage, at least 2 matches per team, at least once on each side. Seeding by win/loss,
  then cumulative score.
- **Day 2:** double-elimination playoffs. Alliances chosen by seeding from Day 1.

---

# Final Project grading

*(From "Final Project Assignment 2026C". Point values may change through the design reviews; changes go on Ed.)*

| Part | Weight |
|---|---|
| Design review progress and participation | **10%** |
| Required functional performance | **50%** |
| Final report (10% of it = completion check on the draft) | **40%** |
| Final competition | up to **+2%** extra credit |
| Individual conversation | **multiplier** on your grade |

## Design reviews (10%)

**4% Concept review** (Nov 5/6, recitation): short presentation to a TA. You may submit slides with a figure of the robot
and its components, plus a list of all major components and where they come from (all chips/drivers/CPUs, sensors, motors,
and mechanical parts over $1). Include parts you already own in the BOM, so budgets stay equal.

**6% Minimum requirements demo** (Nov 19/20, recitation; makeup in person by Nov 25). **Required before any performance points count:**
1. Robot dimensions meet every spec, including the Top Hat position.
2. Control the robot to push a cube.
3. Transmit WiFi usage to the Top Hat at 2 Hz over I2C.
4. Robot is immobilized when the Top Hat reports 0 SP.

For full credit, also show:

5. The mobile base attacking a (stationary) whisker switch.
6. Reading its position with the Vive.
7. Reading the beacon frequency.

## Required functional performance (50%)

Graded in GM lab; sign-up slots around **Dec 10** (tentative), or any office hours before then.
- Each task runs in **2 minutes**; tasks may be reset and run back to back.
- **No reprogramming or changes between tasks.** Sensors, the web page, or on/off switches may choose which task to run.
- Robots and objects start in game start positions (e.g. red robot starts on the red side and crosses to score in the red goals).
- For autonomous tasks the robot may start holding a cube.
- Minimum requirements (above) must pass first.

**Get 50 points for full marks.** 4-person teams need 57 for 50 (derated to 7/8).

| Task | Points | Time limit |
|---|---|---|
| Attendance at competition | 2 (1 per day, partial for partial team) | |
| Manual: pick up and score a cube | 5 | |
| Solder all electronics | 3 | |
| Drive up the ramp | 3 | |
| Read beacon | 3 | |
| Tackle a moving TA bot | 5 | |
| **Autonomous:** cover 3 Vive locations | 9 (3 each) | 30 s each |
| **Autonomous:** full circuit **wall follow** | **10** (partial = % of circuit) | 1 min |
| **Autonomous:** score low goal | 3 | 1 min |
| **Autonomous:** score high goal | 3 | 1 min |
| **Autonomous:** find and read beacon | 3 | 1 min |
| **Autonomous:** find and score a cube, 3× | 12 (4 per cube) | 90 s |
| **Autonomous:** read beacon and score the active goal | 4 | 1 min |

**65 possible.** Above 50 earns extra credit: up to 5 points (3-person team) or 3 (4-person team), at
(points above full credit) / (number of team members).

## Individual conversation (grade multiplier)

Scheduled individually with the professor or a TA. You'll be asked about your system and design choices to check your
own understanding (and guard against over-reliance on AI).

| Multiplier | Level | Looks like |
|---|---|---|
| 1.0 | Thorough understanding | Explain any subsystem in your own words, explain design choices, handle follow-ups confidently. Small self-corrected slips are fine. |
| 0.95 | Good, one gap | One area of your understanding is shaky. |
| 0.9 | Significant gaps | Can describe what a subsystem does at a high level but not how or why; rely on reading code or notes; several follow-ups unanswered. |
| 0.8 | Substantial gaps | Even with prompting, can't correctly explain how a subsystem works. |

## Final report (40%)

No late submissions.
- **Draft due Mon Dec 7** (last day of classes): worth the 10% completion check.
- **Final due Tue Dec 15**: a separate Gradescope assignment.

**Draft (Dec 7) rules:**
- Must include: Functionality, Mechanical Design, Electrical Design, Processor and code architecture, and the Appendix.
  Retrospective not required. Code not required yet.
- Unfinished prompts get a placeholder in **[square brackets], highlighted yellow**, e.g.
  *[Detailed description of the code architecture ...]*.
- **At most 2 placeholders per section and 6 in total** across those five sections. Prompts marked *final report only*
  don't count toward the limit.
- Graded for completion, not writing quality. Items that don't really meet a requirement can count as missing (e.g. CAD
  must be real CAD screenshots or measured drawings, not rough sketches).
- The Dec 15 version revises the draft; it can't replace a minimal draft with a whole new report.

**Sections.** Enough detail that someone could replicate your work. Cover every prompt.

**Functionality**
- High-level description of the design and your strategy to win, with the reasons for your design choices.
- Approach for every function.
- What worked, what didn't, and why. *(final only)*
- One nice photo and the BOM in the Appendix.

**Mechanical design**
- Detailed enough for someone who's never seen the robot to rebuild it (e.g. how the Top Hat is mounted, how actuators are mounted, how the frame holds together).
- Intended vs actual mechanical performance (wheels, steering, motors, ...).
- Iteration: what you tried that failed and what you learned. *(final only)*
- Measured drawings (e.g. CAD) in the Appendix.

**Electrical design**
- Detailed enough to replicate.
- Intended vs actual performance (motor drivers, sensors, noise, ...).
- Iteration: what failed and what you learned. *(final only)*
- **Estimated current draw** of the circuit.
- Schematics in the Appendix.

**Processor and code architecture**
- Detailed enough to replicate.
- **Block diagram** of how the MCUs connect logically.
- Software approach, including how each task is done.
- Iteration: what failed and what you learned. *(final only)*
- Upload all code to Gradescope (separate code assignment).

**Retrospective** (not graded; each member writes their own paragraph): most important thing you learned, best parts of
the class, what you struggled with most, what you'd improve, thoughts on gameplay, anything else.

**Appendix**
- Code goes to the *Final Project Code* Gradescope assignment, not the appendix. *(final only)*
- **BOM:** items and quantities (skip screws, resistors, etc.). Give costs for anything bought from your allocation or
  other sources. Costs can be skipped for GM lab ministore items and TA-provided kit parts (e.g. yellow motors, ESP32 C3).
  Final robot parts must not exceed **$50 per team member**.
- Datasheets (links or copies) for every part not from the ministore.
- Schematics of all circuits.
- A nice photo or rendering of the full robot.
- CAD or mechanical drawings highlighting anything special.
- Links to videos of functionality. *(final only)* To earn back partial credit for a performance task, say so next to the link.
- Optional: fun competition videos. *(final only)*
