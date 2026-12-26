# Storm Notice

A small battery sensor that you can print and build yourself. It listens for the radio crackle of lightning and tells you that a storm may be near, and roughly how far away.

> [!IMPORTANT]
> **This is a convenience, not a safety device.** It misses lightning, and it can report lightning that is not there. **It must never decide whether it is safe to be outside.** No message does not mean no lightning, and the end of a message does not mean that the storm is over. If you hear thunder or see lightning, go into a solid building or a closed car at once, and wait until 30 minutes after the last thunder. Follow the warnings of your weather service, in India the IMD and its Damini app.

| Closed | Battery pack tipped out to charge |
|---|---|
| ![The closed storm notice on a wall, with a bolt of lightning on its lid](docs/images/closed.png) | ![The battery pack tipped out of the case](docs/images/pack_out.png) |

The case is 75 mm wide, 84 mm tall and 24 mm deep.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

## What it does

- **Tells you when it hears lightning near.** The first notice comes after three events within 15 minutes, with a storm at 20 km or nearer. You can change the distance.
- **Gives a rough distance** in kilometres to the front of the storm, and how many events it heard in the last hour.
- **Tries not to be fooled** by your switches, motors and its own radio. [More below](#electrical-noise).
- **Says when it cannot hear.** Too much electrical noise or a loose wire shows as a fault, not as a quiet sky.
- **Runs for months on one charge.** The battery pack snaps out and charges from a standard USB charger and cable. [More below](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform, or to a LoRaWAN gateway. You can switch later without opening it.

```mermaid
flowchart LR
  A[Lightning, up to about 40 km] -- radio crackle --> B[Lightning sensor]
  B --> C[Three events in 15 minutes?]
  C -- notice over LoRa --> R[Home receiver]
  C -- notice over LoRaWAN --> G[Gateway and network server]
  R -- home Wi-Fi --> S[Boodskap]
  G --> S
```

Good uses, all indoors: close the windows, save your work before the power goes, charge the torch, or unplug the TV and the router while there is no thunder yet. Once you hear thunder, leave plugs and cables alone, and leave the washing outside.

## How it fits together

![Cutaway of the storm notice on a wall: the lightning sensor at the bottom left, the radio above it, and the battery pack on the right](docs/images/cutaway.png)

![Exploded view of the storm notice with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the wires, screws, antenna and battery contacts are not drawn.

## Parts and cost

About **₹4,300** before delivery. Prices were listed by Indian shops in December 2026, and those marked "est." are our estimates. Check them before you buy. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Lightning sensor board DFRobot SEN0290, with the AS3935 chip ([Makerbazar](https://makerbazar.in/products/dfrobot-gravity-lightning-distance-sensor)) | 1,999 |
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| M2.5 × 8 mm screws: 3 pan head, 4 countersunk | 30 (est.) |
| About 66 g of PETG or ASA filament | 75 (est.) |
| For the wall: 2 pan head screws of 4 mm and 2 countersunk screws of 3.5 mm, stainless, with plugs | 20 (est.) |
| Wire, heat-shrink tube, mounting tape, 1 mm double-sided foam tape, epoxy | 150 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**Other sensor boards.** The chip is in production, and other boards carry it too, such as SparkFun's and the cheaper CJMCU-3935. They need other rails in the lid (`board_l` and `board_w` in [`lid.part.txt`](hardware/source/lid.part.txt)), and their pins and I2C address can differ. The program expects address 0x03.

## Electrical noise

The sensor is an AM radio tuned to 500 kHz, where lightning crackles. So do motors, light switches, chargers, dimmers, and electronics of our own. This is what the design does about it:

- **Our own radio.** The sensor is switched off while the unit sends, and is set up afresh after that.
- **Our own electronics.** The coil of the sensor sits at the far end of the case from the radio, and away from the battery contacts' magnets. The processor's switching power converter stays off. The charger is in the pack, so that it can be away while it works.
- **Single clicks.** The sensor sorts out much of what does not look like lightning. The program then wants three events within 15 minutes.
- **Steady noise.** It raises its noise limit step by step, and lowers it again after a quiet hour. If it was deaf for more than half of the last 10 minutes, it reports `sensor_fault` and stops saying "no storm".
- **Aging and heat.** It tunes its antenna by itself at each start, and tests its registers, antenna and signal wire with every report.

None of this makes it certain. How well it works in a real home is not known yet.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board, the battery cell and the sensor board before you print. Their sellers do not state every size. If yours differ, change `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt), `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt), or `board_l` and `board_w` in [`lid.part.txt`](hardware/source/lid.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one.

Use PETG or ASA with 4 walls and 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. The lid lies on its face and is printed solid. PLA is not a good choice, because the charger gets warm and the latch bends often. Do not use filament with metal or carbon in it, which would shield the sensor.

| File in [`hardware/stl`](hardware/stl) | Copies |
|---|---|
| `case.stl`, `lid.stl` | 1 each |
| `pack_shell.stl`, `pack_cover.stl` | 1 each, and 1 more of each for a spare pack |

[`storm_notice_plate.3mf`](hardware/storm_notice_plate.3mf) holds all four parts together, and [`storm_notice.step`](hardware/storm_notice.step) is for changing them in a CAD program.

**Strength.** We simulated single printed parts in PETG at 40 °C and aimed for twice the strength needed. These are estimates and not a physical test.

| Load | Times the strength needed |
|---|---|
| Lid, pressed with a thumb at 50 N (5 kg) | 2.2 |
| Case on its four wall screws, pushed down at 100 N (10 kg) | 2.3 |
| Case on its four wall screws, pulled off the wall by the lid at 20 N (2 kg) | 8.1 |
| Case on its four wall screws, with its own weight (2.5 N) for 10 years | 17 |

A poor print can break at the thumb load and at the 100 N push, so do not hang anything on it. The pack and its latch are shared with our other indoor products, and were simulated there: 20 N on the latch and its parts came out between 2.3 and 2.9. The wall screws, their plugs and falls were not simulated. **Print one pack first and try the latch,** because its release was calculated and not tried.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

There is also a [PDF to print](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| Sensor board + | 3V3 |
| Sensor board − | GND |
| Sensor board C (clock, SCL) | D0 |
| Sensor board D (data, SDA) | D6 |
| Sensor board IRQ | D7 |

The sensor board runs on 3.3 V. Do not connect it to 5V or to the battery. Leave both of its address switches at 1. The radio board uses D1 to D5 and D8 to D10, so leave those free. Pin D0 needs [a cut first](#cut-pin-d0-before-you-join-the-two-boards). The BAT pads are under the XIAO: solder that lead before the radio board covers them. Keep the sensor's wires under about 10 cm and away from the LoRa antenna.

**Take the red PWR light off the sensor board,** or the small resistor next to it. It is always on, and we assume that it takes 1 to 2 mA. That alone would empty the battery in one to two months.

### Cut pin D0 before you join the two boards

The radio board has a 10 kΩ resistor from D0 to 3V3 and a small button from D0 to GND. The sensor's wire must not share them.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead. Wear glasses, because the end flies off.
2. Join the two boards. With no battery and no USB, measure between D0 on the XIAO and 3V3. The meter must **not** show about 10 kΩ. If it does, the pin still touches the radio board.
3. Only then solder the sensor's C wire to D0 on the XIAO itself.

## Circuit board

The pictures of the board are [at the top of this page](#storm-notice).

The board replaces the wiring above. The radio boards and the sensor board are the same bought ones, and the program does not change. Our cost list is for the hand-wired unit and leaves the board out.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/storm_notice_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

- **It stops 10 mm short of the sensor's coil,** seen from the front, because copper under the coil would weaken its hearing. By how much our distance helps has not been measured.
- **Two things that the wired version does not have:** a transistor that keeps a battery with swapped wires away from the XIAO, and capacitors that calm the supply of the sensor and the radio.
- **D0 needs no cut here.** The board does not join it to the radio board. Never plug the radio board straight onto the XIAO when you use this board.
- **The PWR light still has to come off** the sensor board.

**Order it** with 2 layers, 1.6 mm thick, with a lead-free finish. Send [`storm_notice_gerbers.zip`](hardware/pcb/fabrication/storm_notice_gerbers.zip). The [parts list](hardware/pcb/fabrication/storm_notice_parts_list.csv) and the [placement file](hardware/pcb/fabrication/storm_notice_placement.csv) are for a maker who also fits the small parts. Choose the shop's part numbers yourself, and check each part's direction in the maker's preview. There is also a [schematic](hardware/pcb/fabrication/storm_notice_schematic.pdf) and an [assembly drawing](hardware/pcb/fabrication/storm_notice_assembly_drawing.pdf).

**Build it** in this order:

1. Solder the small parts, and then the two sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes, plus to plus and minus to minus. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the radio board. Plug it on **face down, with its button at the end marked BUTTON.** The other way round puts the supply on the wrong pins. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Make the sensor's cable: +, −, C, D and IRQ of the sensor board go to the names beside the 5-pin plug LIGHTNING. The 2-pin plug BATTERY takes the wires from the case's contacts. It has another size, so the two cannot be swapped.
6. Power it from USB first, without the battery, and load the program. Then take USB off, check the battery's plus and minus with a meter, and plug it in.
7. Put in the wall screw at the latch end before the board, because the board covers its edge. Cut the pins under the board to 2 mm or less. Then fix the board on its three posts with **M2 × 5 mm screws. Longer ones come through the floor.**

The parts of the board fit the case in the 3D model. The height of the radio board's sockets (8.5 mm), the thickness of both radio boards (1.2 mm) and the size of the sensor's plugs are our estimates. Measure a kit before you order.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**. The lightning sensor needs no library.
3. Open `firmware/storm_notice`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Putting it together

For the hand-wired unit, first [cut pin D0](#cut-pin-d0-before-you-join-the-two-boards). With the [circuit board](#circuit-board), follow its own list in place of steps 4 and 5. Either way, load the firmware and try everything on the table.

1. Take the PWR light off the sensor board, and solder a wire to its IRQ pad. The other four wires go through its white plug.
2. Stick a 20 × 16 mm piece of 1 mm foam tape between the rails in the lid, and press the back of the sensor board onto it. **The end with the coil points away from the radio,** to the lower tip of the engraved bolt. The parts of the board face into the case.
3. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
4. Solder everything as in the wiring diagram, and insulate every joint.
5. Stick in the radio at the latch end, between the case's small posts and the wall screw, with the antenna flat along the outer wall near it, away from the coil.
6. Wire the pack, and finish all other soldering before the cell goes in: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself. If you change the cell's plug, do one wire at a time. No screw or wire end may touch the cell.
7. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover, and screw on the lid without pinching a wire.
8. Do the [check](#check-it) on the table. Then take the lid off, fix the case with its four screws, and screw the lid on again. Put the pack's two tabs into the lower slots, and press the upper end in until it clicks. It then starts, and tunes the sensor's antenna in its final place.

## Where to put it

- **Indoors, upright on a wall, with the pack's latch at the top and the bolt on the lid upright.** The coil then lies level. We expect that to hear best, though the chip's maker says that the direction should not matter. Flat on a shelf also keeps it level.
- A few metres away from the fridge, the AC, fans, pumps, the inverter, LED drivers, chargers, the TV and phones, and not right over wiring in the wall. On an upper floor and near an outside wall is better.
- Not on or behind metal, and not in a metal cupboard.
- Fix it with **all four screws**: two 4 mm pan head screws behind the battery pack, and two 3.5 mm countersunk screws in the ends of the other bay, under the lid. Take stainless steel, because the lower end screw sits close to the coil. Check for wires and pipes before you drill. Do not hang it over a bed or a cot.
- Try the place first. With `TRIAL 1` it prints over USB what the sensor hears. A laptop on its own charger makes noise too, so unplug that charger.

## Check it

1. **Listen on the table.** Set `TRIAL` to 1 in [`config.h`](firmware/storm_notice/config.h), upload, and open the Serial Monitor. It should say "Listening" with an antenna frequency from 482500 to 517500 Hz. Switch a motor or a light nearby: you should see disturbances. A FAULT means that a wire or the address is wrong.
2. **Test the notice all the way to your phone.** With `TRIAL` at 2 it pretends a storm at 8 km once after every start. Set it back to 0 after that.
3. **Compare it with a real storm.** Stay indoors, and compare it with the Damini app or a lightning map. Do this for several storms before you rely on it for anything, and never for safety.
4. If it reports storms under a clear sky, move it first. Then lower `sensitivity`.

There is no simple tool that makes real lightning signals. A piezo lighter's spark is not one: the chip is made to refuse such things.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The storm notice has its own card there.
2. Open the card's settings to give it a name and to change how it works.

| Name | Meaning |
|---|---|
| `alarm` | a storm seems to be within the distance that you chose |
| `lightning_distance_km` | estimated distance to the front of the storm, 0 for overhead. It is left out when no storm is known |
| `count` | events that it took for lightning in the last 60 minutes, also when they were too few for a storm |
| `sensor_fault` | it cannot hear: a wire, the sensor, or too much noise. `alarm` and `count` are then left out, unless a warning still stands |
| `battery_mv`, `battery_low` | its battery |

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 3600 | Time between reports under a quiet sky. A new storm is told at once |
| `threshold` | 20 | Tells you about storms at this distance or nearer, 1 to 40 km |
| `hold_min` | 30 | How long the notice stays after the last near event. **Its end is not an all-clear** |
| `sensitivity` | 8 | 10 hears the most, 1 is the least easily fooled |

While a storm is about, it sends the new distance and count every 10 minutes at most. Over LoRaWAN, where air time is short, it can only send a few early reports, so a change or the end of a storm may come up to an hour late.

Change them on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the unit again.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"threshold": 15}`. `{"link": "receiver"}` goes back to the home receiver.

## Battery

**Expected life: nine to twelve months on one charge.** This is a calculation and not a measurement. It takes 4 to 5.5 mAh a day from about 1500 usable mAh. The sensor listens all the time and takes about 0.07 mA for it, or 1.7 mAh a day. The rest is for waking once a second, the reports, and the battery's own loss. A stormy month, a noisy place, a weak radio link and a hot room shorten the life. **It needs the PWR light taken off,** as described under [Wiring](#wiring).

There is no solar panel, because rooms are too dark for one. To charge:

1. Press the button at the pack's upper end toward the pack, and tip that end out. Hold the pack, because its lower end is only hooked in. The rest stays on the wall.
2. Plug a standard USB cable and charger into the pack's USB-C socket. It takes two to three hours.
3. Lower tabs in first, then press the upper end in until it clicks.

A second pack avoids the gap. The receiver says when the battery is low. It cannot show that the pack is charging: the light on the charger board does that.

> [!WARNING]
> - Do not charge during a thunderstorm. A surge on the mains can come through the charger.
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell.
> - Keep the pack and loose contacts away from small children. The magnets are dangerous if swallowed.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **It misses lightning.** The chip's data sheet shows that it catches well under all of the strikes, and fewer the farther away they are. Walls, metal and noise make that worse. It also cannot hear for a few seconds around each of its own reports.
- **The first strike can be the near one.** The program waits for three events, so a storm that forms overhead can strike before any notice.
- **It can be fooled.** A motor or a bad switch can look like lightning, three times in a row too.
- **The distance is a rough guess** to the front of the storm, from the strength of what it heard. The chip gives it in steps, from 5 to 40 km. It does not know the direction.
- **Reports can get lost or come late,** and the power, the router or the internet often fail in a storm.
- **It does not protect anything** from lightning or surges.
- **A restart forgets.** The storm and the count start again at zero after the battery pack was out or the USB port was used.
- **For dry rooms only.**
- **Privacy on the radio.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the storm notice and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 160 x 135 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

What is **untested**: everything on real hardware. That is the sensor's answers, its hearing in a home and in this case, the noise plan, the share of storms missed and of false notices, the circuit board, the fit of the printed parts, the latch and the contacts, the radio's range, and the battery life. The first thing to try is whether the chip keeps working well when it is switched off and on around each radio report, because it may forget its storm estimate then.

What to **improve**:

- Field tests through at least one monsoon season, against a professional lightning network, in several homes. Publish the share missed and the share of false notices.
- One circuit board with its own certified radio module and the sensor chip on it, with the coil laid out as the chip's maker advises, a clean supply of its own for the sensor, no PWR light, and each antenna tuned at the end of the line.
- Add the weather service's own lightning warnings on the server, and show both. The local sensor should never overrule them.
- A battery pack with keyed contacts that cannot be shorted by a coin, a charger with a temperature sensor and a slower current, and a real fuel gauge.
- A key for each unit instead of one for all, encryption on the home link, and signed updates.

**Standards and approvals** to look at with a test laboratory. This list is a starting point and not legal advice:

| Subject | Where to look |
|---|---|
| Radio in India | Equipment type approval from the WPC wing, for the 865 to 868 MHz band |
| Radio elsewhere | RED with EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Electrical safety and EMC | IEC 62368-1, EN 301 489 |
| Materials and waste | RoHS, and India's e-waste and battery waste rules |
| Connected products | ETSI EN 303 645 for security, LoRaWAN certification by the LoRa Alliance |
| Thunderstorm warning | IEC 62793 covers thunderstorm warning systems. This design does not meet it. Do not sell it for the safety of people without that work |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/storm_notice`](firmware/storm_notice) | The program. `storm_notice.ino`, `storm_logic.h` and `as3935.h` are about lightning. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, and the source of the 3D model with its strength tests in `source`. The circuit board for KiCad 9 is in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
