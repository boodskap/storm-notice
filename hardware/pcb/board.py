"""Storm notice board for the indoor case. x and y are the case's own (as in case.part.txt).
It ends at x = -18.2, well before the lightning sensor's coil at x = -31: copper near the coil would spoil its hearing."""
from boardkit import Board, run
b = Board("storm_notice", "Storm notice board",
          outline=[(-18.2, 41.7), (32.4, 41.7), (32.4, 70.7), (-18.2, 70.7)],
          radius=1.0, holes=[(29.6, 43.9, 2.2), (-15.4, 43.9, 2.2), (-15.4, 68.4, 2.2)],
          notes=["Pins as in storm_notice.ino: D0 clock, D6 data, D7 signal of the lightning sensor.",
                 "The clock and data lines rest high through the pull-ups that the program switches on in the XIAO."])
b.core(xiao=(4.5, 57.0), wio=(23.1, 57.0), rot=0, d0="SCL", d6="SDA", d7="IRQ")
b.battery(plug=(-9.7, 45.2), fet=(19.6, 64.2), res=(24.4, 64.2))
b.radio_caps(c10u=(19.6, 60.4), c100n=(24.4, 60.4))
B = "Lightning sensor (DFRobot SEN0290)"
b.jst("J2", "XH", 5, "LIGHTNING", {1: "+3V3", 2: "GND", 3: "SCL", 4: "SDA", 5: "IRQ"}, (-15.0, 51.2), 90, {1: "+", 2: "-", 3: "C", 4: "D", 5: "IRQ"}, B)
b.cap("C3", "10uF", {1: "+3V3", 2: "GND"}, (-7.2, 50.6), 90, "0805", "X5R 10 V", B)
b.cap("C4", "100nF", {1: "+3V3", 2: "GND"}, (-7.2, 56.2), 90, "0805", "X7R 16 V", B)
run(b)
