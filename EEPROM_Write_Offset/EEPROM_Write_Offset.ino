// Code to read/write calibration (offset + steps/rev) into Arduino EEPROM

#include <EEPROM.h>

static const int EE_ADDR_OFFSET = 0;
static const int EE_ADDR_STEPS  = sizeof(int);

int calOffsetGet = -1;
int calStepsGet  = -1;

// Serial input stuff
const byte numChars = 32;
char receivedChars[numChars];
bool newData = false;

void setup() {
  Serial.begin(115200);
  Serial.println("init");
  printCurrent();
}

void loop() {
  recvWithEndMarker();
  if (newData) {
    handleCommand(receivedChars);
    newData = false;
  }
}

void printCurrent() {
  EEPROM.get(EE_ADDR_OFFSET, calOffsetGet);
  EEPROM.get(EE_ADDR_STEPS,  calStepsGet);
  Serial.print("Offset in EEPROM: "); Serial.println(calOffsetGet);
  Serial.print("Steps  in EEPROM: "); Serial.println(calStepsGet);
  Serial.println("Commands:  O=<int>   e.g. O=15   |  S=<int>   e.g. S=512   |  READ");
}

void handleCommand(const char* s) {
  // trim leading spaces
  while (*s == ' ' || *s == '\t') ++s;

  if (strncasecmp(s, "READ", 4) == 0) {
    printCurrent();
    return;
  }

  if ((s[0] == 'O' || s[0] == 'o') && s[1] == '=') {
    int val = atoi(s + 2);
    EEPROM.put(EE_ADDR_OFFSET, val);
    Serial.print("Wrote Offset: "); Serial.println(val);
    printCurrent();
    return;
  }

  if ((s[0] == 'S' || s[0] == 's') && s[1] == '=') {
    int val = atoi(s + 2);
    EEPROM.put(EE_ADDR_STEPS, val);
    Serial.print("Wrote Steps: "); Serial.println(val);
    printCurrent();
    return;
  }

  Serial.println("Unrecognized. Use O=<int>, S=<int>, or READ");
}

void recvWithEndMarker() {
  static byte idx = 0;
  while (Serial.available() > 0 && !newData) {
    char rc = Serial.read();
    if (rc != '\n' && rc != '\r') {
      if (idx < numChars - 1) { receivedChars[idx++] = rc; }
    } else {
      receivedChars[idx] = '\0';
      idx = 0;
      newData = true;
    }
  }
}
