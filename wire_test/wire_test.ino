// wire_test.ino — check the perfboard wiring WITHOUT a multimeter.
//
// The XIAO tests its own wires. Every signal pin gets a weak internal
// "pull-up" (it sits at 3.3 V unless something drags it down). Then:
//   * if a pin reads LOW with nobody driving it  -> that wire touches GND
//   * the sketch drives each pin LOW in turn; any other pin that follows it
//     LOW is connected to it (through your test jumper, or a solder bridge).
//
// HOW TO USE
//   1. UNPLUG THE DISPLAY from the 8-pin connector. Leave everything else.
//   2. Flash this sketch (same board settings as the clock). Open the Serial
//      Monitor at 115200 baud.
//   3. Take one short bare wire (a male-male jumper, or a 3 cm piece of the
//      yellow solid wire with both ends stripped).
//   4. Push one end into the connector hole that goes on the display's GND pin.
//      Push the other end into each of the other holes, one at a time.
//      The monitor names the XIAO pin you reached. The orange LED on the XIAO
//      lights while any connection is seen.
//
//   Hole (display label) -> monitor should say
//     CS          -> D1
//     RESET       -> D2
//     DC/RS       -> D3
//     SDI (MOSI)  -> D10
//     SCK         -> D8
//   Pressing the clock's button should report D0 (button) -> GND.
//
//   Nothing printed for a hole   -> that wire or one of its solder joints is open.
//   A different pin than listed  -> wires swapped. Fix the order, not the code.
//   Two pins at once, or a pin
//   showing up with NO jumper    -> solder bridge / short. Look for blobs
//                                   joining neighbouring pads.
//   Nothing at all, for any hole -> the GND wire itself is broken.
//
// DO NOT poke the VCC or LED holes into the signal holes: if VCC is wired to
// the XIAO's 5V pin, 5 V on a signal pin can damage the ESP32. Power wires are
// checked by looking at the backlight instead (see the chat notes).

#include <Arduino.h>

struct TestPin {
  uint8_t pin;
  const char *name;
};

TestPin PINS[] = {
  {D1,  "D1 (display CS)"},
  {D2,  "D2 (display RESET)"},
  {D3,  "D3 (display DC/RS)"},
  {D10, "D10 (display SDI/MOSI)"},
  {D8,  "D8 (display SCK)"},
  {D0,  "D0 (button)"},
};
const int N = sizeof(PINS) / sizeof(PINS[0]);

const int STATUS_LED = LED_BUILTIN;  // XIAO ESP32-S3 user LED, lit when LOW

String lastReport = "";
String candidate = "";
int stableCount = 0;

void allPullup() {
  for (int i = 0; i < N; i++) pinMode(PINS[i].pin, INPUT_PULLUP);
}

String scan() {
  String out = "";
  bool toGnd[N];

  // 1) Nobody driving: a LOW pin is tied to GND.
  allPullup();
  delay(3);
  for (int i = 0; i < N; i++) {
    toGnd[i] = digitalRead(PINS[i].pin) == LOW;
    if (toGnd[i]) out += String("  ") + PINS[i].name + "  <->  GND\n";
  }

  // 2) Drive one pin LOW at a time, see who follows.
  for (int i = 0; i < N; i++) {
    if (toGnd[i]) continue;
    pinMode(PINS[i].pin, OUTPUT);
    digitalWrite(PINS[i].pin, LOW);
    delay(2);
    for (int j = i + 1; j < N; j++) {
      if (toGnd[j]) continue;
      if (digitalRead(PINS[j].pin) == LOW)
        out += String("  ") + PINS[i].name + "  <->  " + PINS[j].name + "   (two signal wires joined!)\n";
    }
    pinMode(PINS[i].pin, INPUT_PULLUP);
  }
  return out;
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 4000) delay(10);
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, HIGH);  // off
  allPullup();

  Serial.println();
  Serial.println("=== Wire test ready (display must be UNPLUGGED) ===");
  Serial.println("Jumper from the GND hole to each other hole:");
  Serial.println("  CS->D1  RESET->D2  DC/RS->D3  SDI->D10  SCK->D8");
  Serial.println("Press the clock button: should show D0 <-> GND");
  Serial.println();

  String first = scan();
  if (first.length()) {
    Serial.println("!! Connected already, with NO jumper in place:");
    Serial.print(first);
    Serial.println("!! If you weren't touching anything, that's a short / solder bridge.");
    Serial.println();
  }
  lastReport = first;
}

void loop() {
  String now = scan();
  digitalWrite(STATUS_LED, now.length() ? LOW : HIGH);

  // Only report after the reading is steady for ~150 ms (wobbly jumper).
  if (now == candidate) {
    stableCount++;
  } else {
    candidate = now;
    stableCount = 0;
  }
  if (stableCount == 5 && candidate != lastReport) {
    lastReport = candidate;
    if (candidate.length()) {
      Serial.println("Connected:");
      Serial.print(candidate);
    } else {
      Serial.println("(nothing connected)");
    }
  }
  delay(30);
}
