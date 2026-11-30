// power_test.ino — check the display's VCC and LED wires WITHOUT a multimeter.
//
// ONLY USE THIS IF VCC AND LED ARE WIRED TO THE XIAO's 3V3 PIN (not 5V).
// 3.3 V on a signal pin is safe; 5 V is not.
//
// Every signal pin is set as an input with a weak internal "pull-down": it sits
// at 0 V unless something lifts it. No pin is ever driven, so connecting one
// to 3.3 V can't hurt anything. If a pin reads HIGH, that wire is touching 3.3 V.
//
// HOW TO USE
//   1. Display UNPLUGGED from the 8-hole connector.
//   2. Upload this sketch, Serial Monitor at 115200 baud.
//   3. U-shaped bare wire: one end in the CS hole and keep it there.
//      Other end into the VCC hole  -> should print "D1 (CS hole) <-> 3V3"
//      Other end into the LED hole  -> should print "D1 (CS hole) <-> 3V3"
//      (Nothing printed = that power wire is broken.)
//   4. NEVER put the U-wire between VCC/LED and the GND hole: that's a short.
//   5. Upload HerPixelClock again afterwards.

#include <Arduino.h>

struct TestPin {
  uint8_t pin;
  const char *name;
};

TestPin PINS[] = {
  {D1,  "D1 (CS hole)"},
  {D2,  "D2 (RESET hole)"},
  {D3,  "D3 (DC/RS hole)"},
  {D10, "D10 (SDI hole)"},
  {D8,  "D8 (SCK hole)"},
};
const int N = sizeof(PINS) / sizeof(PINS[0]);

const int STATUS_LED = LED_BUILTIN;  // lit when LOW

String lastReport = "";
String candidate = "";
int stableCount = 0;

String scan() {
  String out = "";
  for (int i = 0; i < N; i++) {
    if (digitalRead(PINS[i].pin) == HIGH) out += String("  ") + PINS[i].name + "  <->  3V3\n";
  }
  return out;
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 4000) delay(10);
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, HIGH);  // off
  for (int i = 0; i < N; i++) pinMode(PINS[i].pin, INPUT_PULLDOWN);
  delay(5);

  Serial.println();
  Serial.println("=== Power wire test ready (display UNPLUGGED, VCC/LED on 3V3 only) ===");
  Serial.println("U-wire: one end in CS hole, other end in VCC hole, then in LED hole.");
  Serial.println("Each should print: D1 (CS hole) <-> 3V3");
  Serial.println("NEVER join VCC or LED to the GND hole.");
  Serial.println();

  lastReport = scan();
  if (lastReport.length()) {
    Serial.println("!! Already at 3V3 with NO wire in place (short to power?):");
    Serial.print(lastReport);
    Serial.println();
  }
}

void loop() {
  String now = scan();
  digitalWrite(STATUS_LED, now.length() ? LOW : HIGH);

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
