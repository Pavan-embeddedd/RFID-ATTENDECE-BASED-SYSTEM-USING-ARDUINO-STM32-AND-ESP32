
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <U8g2lib.h>

// ==================================================
// PIN CONFIGURATION
// ==================================================

#define RFID_SS       10
#define RFID_RST      A2

#define TRIG_PIN      A0
#define ECHO_PIN      A1

#define TEA_BUTTON    2
#define LUNCH_BUTTON  3
#define EXIT_BUTTON   4

#define BUZZER_PIN    5

#define MAX_TEA_BREAKS 5

// ==================================================
// MODULES
// ==================================================

MFRC522 rfid(RFID_SS, RFID_RST);

U8G2_SH1106_128X64_NONAME_1_HW_I2C display(
  U8G2_R0, U8X8_PIN_NONE
);

// ==================================================
// EMPLOYEE DATABASE
// ==================================================

struct Employee {
  byte uid[4];
  const char *id;
  const char *name;
  const char *role;
};

Employee employees[4] = {
  {{0x72, 0xAF, 0xDF, 0x5C}, "SPX001", "Yashwanth", "Manager"},
  {{0xB2, 0x88, 0x16, 0x07}, "SPX002", "Pavan", "Technical Lead"},
  {{0xBB, 0x2E, 0x29, 0x07}, "SPX003", "Jeevan", "Marketing Lead"},
  {{0x34, 0x56, 0x4F, 0x06}, "SPX004", "Chinni", "Student"}
};

const byte EMPLOYEE_COUNT = 4;

// ==================================================
// ATTENDANCE STRUCTURE
// ==================================================

enum BreakType {
  NO_BREAK,
  TEA_BREAK,
  LUNCH_BREAK
};

struct Attendance {
  bool loggedIn;
  unsigned long loginTime;

  BreakType activeBreak;
  unsigned long breakStart;

  byte teaCount;
  unsigned long teaTotal;
  unsigned long teaDurations[MAX_TEA_BREAKS];

  bool lunchTaken;
  unsigned long lunchTotal;
};

Attendance records[EMPLOYEE_COUNT];

// ==================================================
// SYSTEM VARIABLES
// ==================================================

int selectedEmployee = -1;
bool menuOpen = false;

unsigned long lastRFIDTime = 0;
byte lastUID[4] = {0, 0, 0, 0};
bool hasLastUID = false;

unsigned long lastDisplayTime = 0;
unsigned long lastDistanceTime = 0;

float distanceCM = 999;

char eventMessage[22] = "";
unsigned long eventUntil = 0;

enum ScreenMode {
  HOME_SCREEN,
  MENU_SCREEN,
  EVENT_SCREEN,
  SUMMARY_SCREEN
};

ScreenMode screenMode = HOME_SCREEN;

// ==================================================
// BUTTON VARIABLES
// ==================================================

bool lastTea = HIGH;
bool lastLunch = HIGH;
bool lastExit = HIGH;

unsigned long teaDebounce = 0;
unsigned long lunchDebounce = 0;
unsigned long exitDebounce = 0;

bool teaStable = HIGH;
bool lunchStable = HIGH;
bool exitStable = HIGH;

// ==================================================
// BUZZER
// ==================================================

void beep(int duration) {
  tone(BUZZER_PIN, 2000, duration);
}

// ==================================================
// DASHBOARD SERIAL EVENT
// Format:
// EVENT,type,id,name,role,value1,value2,value3,value4,value5
// ==================================================

void sendDashboardEvent(
  const char *type,
  int index,
  unsigned long value1 = 0,
  unsigned long value2 = 0,
  unsigned long value3 = 0,
  unsigned long value4 = 0,
  unsigned long value5 = 0
) {
  Serial.print(F("EVENT,"));
  Serial.print(type);
  Serial.print(',');
  Serial.print(employees[index].id);
  Serial.print(',');
  Serial.print(employees[index].name);
  Serial.print(',');
  Serial.print(employees[index].role);
  Serial.print(',');
  Serial.print(value1);
  Serial.print(',');
  Serial.print(value2);
  Serial.print(',');
  Serial.print(value3);
  Serial.print(',');
  Serial.print(value4);
  Serial.print(',');
  Serial.println(value5);
}

// ==================================================
// TIME FORMAT
// ==================================================

void formatTime(unsigned long ms, char *buffer) {

  unsigned long seconds = ms / 1000;
  unsigned long hours = seconds / 3600;

  unsigned int minutes = (seconds % 3600) / 60;
  unsigned int secs = seconds % 60;

  sprintf(buffer, "%02lu:%02u:%02u",
          hours, minutes, secs);
}

// ==================================================
// DISTANCE SENSOR
// ==================================================

float readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 25000);

  if (duration == 0) return 999;

  return duration * 0.0343 / 2;
}

// ==================================================
// OLED HOME
// ==================================================

void showHome() {

  screenMode = HOME_SCREEN;

  display.firstPage();

  do {
    display.setFont(u8g2_font_6x12_tf);

    display.drawStr(10, 12, "OFFICE ATTENDANCE");
    display.drawHLine(0, 17, 128);

    display.drawStr(8, 34, "SCAN EMPLOYEE CARD");

    if (distanceCM > 0 && distanceCM < 5) {
      display.drawStr(25, 49, "PERSON DETECTED");
    }
    else {
      display.drawStr(25, 49, "WAITING...");
    }

    display.drawStr(5, 63, "Ready for next employee");

  } while (display.nextPage());
}

// ==================================================
// EMPLOYEE DETAILS
// ==================================================

void showEmployee(int index, const char *message) {

  display.firstPage();

  do {
    display.setFont(u8g2_font_6x12_tf);

    display.drawStr(0, 12, employees[index].name);
    display.drawStr(0, 25, employees[index].id);
    display.drawStr(0, 38, employees[index].role);

    display.drawHLine(0, 43, 128);
    display.drawStr(0, 59, message);

  } while (display.nextPage());
}

// ==================================================
// EVENT MESSAGE
// ==================================================

void showEvent(int index, const char *message) {

  screenMode = EVENT_SCREEN;

  strncpy(eventMessage, message, sizeof(eventMessage) - 1);
  eventMessage[sizeof(eventMessage) - 1] = '\0';

  showEmployee(index, eventMessage);

  eventUntil = millis() + 2500;
}

// ==================================================
// EMPLOYEE MENU
// ==================================================

void showMenu(int index) {

  selectedEmployee = index;
  menuOpen = true;

  screenMode = MENU_SCREEN;

  display.firstPage();

  do {
    display.setFont(u8g2_font_6x12_tf);

    display.drawStr(0, 10, employees[index].name);
    display.drawStr(0, 22, employees[index].id);

    display.drawHLine(0, 26, 128);

    display.drawStr(0, 38, "D2: Tea Break");
    display.drawStr(0, 50, "D3: Lunch Break");
    display.drawStr(0, 62, "D4: Exit / Logout");

  } while (display.nextPage());
}

// ==================================================
// FIND EMPLOYEE
// ==================================================

int findEmployee() {

  if (rfid.uid.size != 4) return -1;

  for (byte i = 0; i < EMPLOYEE_COUNT; i++) {

    bool match = true;

    for (byte j = 0; j < 4; j++) {

      if (rfid.uid.uidByte[j] != employees[i].uid[j]) {
        match = false;
        break;
      }
    }

    if (match) return i;
  }

  return -1;
}

// ==================================================
// LOGIN
// ==================================================

void employeeLogin(int index) {

  Attendance &r = records[index];

  r.loggedIn = true;
  r.loginTime = millis();

  r.activeBreak = NO_BREAK;
  r.breakStart = 0;

  r.teaCount = 0;
  r.teaTotal = 0;

  for (byte i = 0; i < MAX_TEA_BREAKS; i++) {
    r.teaDurations[i] = 0;
  }

  r.lunchTaken = false;
  r.lunchTotal = 0;

  selectedEmployee = -1;
  menuOpen = false;

  beep(150);

  Serial.println(F("\n--- LOGIN SUCCESS ---"));
  Serial.print(F("Name: "));
  Serial.println(employees[index].name);

  Serial.print(F("ID: "));
  Serial.println(employees[index].id);

  Serial.print(F("Role: "));
  Serial.println(employees[index].role);

  sendDashboardEvent("LOGIN", index);

  showEvent(index, "LOGIN SUCCESS");
}

// ==================================================
// START TEA BREAK
// ==================================================

void startTea(int index) {

  Attendance &r = records[index];

  if (!r.loggedIn) {
    showEvent(index, "LOGIN REQUIRED");
    return;
  }

  if (r.activeBreak != NO_BREAK) {
    showEvent(index, "END CURRENT BREAK");
    return;
  }

  if (r.teaCount >= MAX_TEA_BREAKS) {
    showEvent(index, "TEA LIMIT REACHED");
    return;
  }

  r.activeBreak = TEA_BREAK;
  r.breakStart = millis();

  r.teaCount++;

  menuOpen = false;
  selectedEmployee = -1;

  beep(120);

  Serial.print(F("Tea break "));
  Serial.print(r.teaCount);
  Serial.println(F(" started"));

  sendDashboardEvent("TEA_START", index, r.teaCount);

  showEvent(index, "TEA BREAK STARTED");
}

// ==================================================
// END TEA BREAK
// ==================================================

void endTea(int index) {

  Attendance &r = records[index];

  unsigned long duration = millis() - r.breakStart;

  r.teaTotal += duration;
  r.teaDurations[r.teaCount - 1] = duration;

  r.activeBreak = NO_BREAK;

  beep(150);

  char timeText[20];
  formatTime(duration, timeText);

  Serial.print(F("Tea break duration: "));
  Serial.println(timeText);

  sendDashboardEvent("TEA_END", index, duration, r.teaCount);

  showEvent(index, "TEA BREAK ENDED");
}

// ==================================================
// START LUNCH BREAK
// ==================================================

void startLunch(int index) {

  Attendance &r = records[index];

  if (!r.loggedIn) {
    showEvent(index, "LOGIN REQUIRED");
    return;
  }

  if (r.activeBreak != NO_BREAK) {
    showEvent(index, "END CURRENT BREAK");
    return;
  }

  if (r.lunchTaken) {
    showEvent(index, "LUNCH ALREADY USED");
    return;
  }

  r.activeBreak = LUNCH_BREAK;
  r.breakStart = millis();

  r.lunchTaken = true;

  menuOpen = false;
  selectedEmployee = -1;

  beep(120);

  showEvent(index, "LUNCH STARTED");

  Serial.println(F("Lunch break started"));

  sendDashboardEvent("LUNCH_START", index);
}

// ==================================================
// END LUNCH BREAK
// ==================================================

void endLunch(int index) {

  Attendance &r = records[index];

  unsigned long duration = millis() - r.breakStart;

  r.lunchTotal += duration;
  r.activeBreak = NO_BREAK;

  beep(150);

  char timeText[20];
  formatTime(duration, timeText);

  Serial.print(F("Lunch duration: "));
  Serial.println(timeText);

  sendDashboardEvent("LUNCH_END", index, duration);

  showEvent(index, "LUNCH ENDED");
}

// ==================================================
// LOGOUT SUMMARY
// ==================================================

void logoutEmployee(int index) {

  Attendance &r = records[index];

  if (!r.loggedIn) {
    showEvent(index, "NOT LOGGED IN");
    return;
  }

  if (r.activeBreak != NO_BREAK) {
    showEvent(index, "END BREAK FIRST");
    return;
  }

  unsigned long officeTime = millis() - r.loginTime;

  unsigned long totalBreak =
    r.teaTotal + r.lunchTotal;

  unsigned long netWork = 0;

  if (officeTime > totalBreak) {
    netWork = officeTime - totalBreak;
  }

  char t[20];

  Serial.println(F("\n===== DAILY ATTENDANCE ====="));

  Serial.print(F("Employee: "));
  Serial.println(employees[index].name);

  Serial.print(F("ID: "));
  Serial.println(employees[index].id);

  Serial.print(F("Role: "));
  Serial.println(employees[index].role);

  Serial.print(F("Tea breaks: "));
  Serial.println(r.teaCount);

  for (byte i = 0; i < r.teaCount; i++) {

    formatTime(r.teaDurations[i], t);

    Serial.print(F("Tea "));
    Serial.print(i + 1);
    Serial.print(F(": "));
    Serial.println(t);
  }

  formatTime(r.lunchTotal, t);
  Serial.print(F("Lunch duration: "));
  Serial.println(t);

  formatTime(officeTime, t);
  Serial.print(F("Total office time: "));
  Serial.println(t);

  formatTime(totalBreak, t);
  Serial.print(F("Total break time: "));
  Serial.println(t);

  formatTime(netWork, t);
  Serial.print(F("NET WORKING TIME: "));
  Serial.println(t);

  sendDashboardEvent("LOGOUT", index, officeTime,
                     r.teaTotal, r.lunchTotal,
                     totalBreak, netWork);

  screenMode = SUMMARY_SCREEN;

  display.firstPage();

  do {
    display.setFont(u8g2_font_5x8_tf);

    display.drawStr(0, 8, employees[index].name);

    formatTime(officeTime, t);
    display.drawStr(0, 19, "Office:");
    display.drawStr(48, 19, t);

    formatTime(r.teaTotal, t);
    display.drawStr(0, 29, "Tea:");
    display.drawStr(48, 29, t);

    formatTime(r.lunchTotal, t);
    display.drawStr(0, 39, "Lunch:");
    display.drawStr(48, 39, t);

    formatTime(netWork, t);
    display.drawStr(0, 51, "Net Work:");
    display.drawStr(48, 51, t);

    display.drawStr(0, 63, "LOGOUT SUCCESS");

  } while (display.nextPage());

  r.loggedIn = false;
  r.activeBreak = NO_BREAK;

  selectedEmployee = -1;
  menuOpen = false;

  eventUntil = millis() + 5000;

  beep(300);
}

// ==================================================
// RFID PROCESSING
// ==================================================

void processRFID() {

  if (!rfid.PICC_IsNewCardPresent()) return;

  if (!rfid.PICC_ReadCardSerial()) return;

  byte uid[4];

  for (byte i = 0; i < 4; i++) {
    uid[i] = rfid.uid.uidByte[i];
  }

  bool sameCard = hasLastUID;

  for (byte i = 0; i < 4; i++) {
    if (uid[i] != lastUID[i]) {
      sameCard = false;
      break;
    }
  }

  // Ignore rapid repeated reads of the same card only.
  if (sameCard && millis() - lastRFIDTime < 1500) {
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    return;
  }

  for (byte i = 0; i < 4; i++) {
    lastUID[i] = uid[i];
  }

  hasLastUID = true;
  lastRFIDTime = millis();

  int index = findEmployee();

  if (index < 0) {

    Serial.println(F("UNKNOWN CARD"));

    screenMode = EVENT_SCREEN;

    display.firstPage();

    do {
      display.setFont(u8g2_font_7x14B_tf);
      display.drawStr(15, 30, "UNKNOWN CARD");
    } while (display.nextPage());

    eventUntil = millis() + 2000;

    beep(400);
  }

  else {

    Attendance &r = records[index];

    Serial.print(F("Card: "));
    Serial.println(employees[index].name);

    if (!r.loggedIn) {
      employeeLogin(index);
    }

    else if (r.activeBreak == TEA_BREAK) {
      endTea(index);
    }

    else if (r.activeBreak == LUNCH_BREAK) {
      endLunch(index);
    }

    else {
      showMenu(index);
    }
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

// ==================================================
// BUTTON DEBOUNCE
// ==================================================

bool pressed(
  byte pin,
  bool &lastReading,
  bool &stableState,
  unsigned long &lastChange
) {

  bool reading = digitalRead(pin);

  if (reading != lastReading) {
    lastReading = reading;
    lastChange = millis();
  }

  if (millis() - lastChange >= 35) {

    if (stableState != reading) {

      stableState = reading;

      if (stableState == LOW) {
        return true;
      }
    }
  }

  return false;
}

// ==================================================
// BUTTON HANDLING
// ==================================================

void checkButtons() {

  if (!menuOpen || selectedEmployee < 0) return;

  int index = selectedEmployee;

  if (pressed(TEA_BUTTON, lastTea, teaStable, teaDebounce)) {
    startTea(index);
  }

  else if (pressed(LUNCH_BUTTON,
                   lastLunch,
                   lunchStable,
                   lunchDebounce)) {
    startLunch(index);
  }

  else if (pressed(EXIT_BUTTON,
                   lastExit,
                   exitStable,
                   exitDebounce)) {

    menuOpen = false;
    selectedEmployee = -1;

    logoutEmployee(index);
  }
}

// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(TEA_BUTTON, INPUT_PULLUP);
  pinMode(LUNCH_BUTTON, INPUT_PULLUP);
  pinMode(EXIT_BUTTON, INPUT_PULLUP);

  pinMode(BUZZER_PIN, OUTPUT);

  for (byte i = 0; i < EMPLOYEE_COUNT; i++) {

    records[i].loggedIn = false;
    records[i].activeBreak = NO_BREAK;

    records[i].teaCount = 0;
    records[i].teaTotal = 0;

    records[i].lunchTaken = false;
    records[i].lunchTotal = 0;
  }

  SPI.begin();

  rfid.PCD_Init();

  display.begin();
  display.setContrast(180);

  Serial.println(F("\nOFFICE ATTENDANCE SYSTEM"));
  Serial.println(F("4 EMPLOYEES READY"));

  beep(150);

  showHome();
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  checkButtons();

  processRFID();

  if (millis() - lastDistanceTime >= 500) {

    lastDistanceTime = millis();

    distanceCM = readDistance();
  }

  if (screenMode == EVENT_SCREEN &&
      millis() >= eventUntil) {
    showHome();
  }

  if (screenMode == SUMMARY_SCREEN &&
      millis() >= eventUntil) {
    showHome();
  }

  if (screenMode == HOME_SCREEN &&
      millis() - lastDisplayTime >= 1000) {

    lastDisplayTime = millis();

    showHome();
  }
}
