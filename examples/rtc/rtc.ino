/*
  RTC example for Sequent Microsystems Super Watchdog with Battery Backup HAT
    -->https://github.com/SequentMicrosystems/Sequent-Watchdog-Library

  Prints the card RTC date and time every second. Set SET_TIME to true and edit the
  values below to set the clock once. See the watchdog example for the wiring options.
*/
#include <SM_WDT.h>

SM_WDT wdt;

const bool SET_TIME = false;

void print2(uint8_t v) {
  if (v < 10) {
    Serial.print('0');
  }
  Serial.print(v);
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  if (!wdt.begin()) {
    Serial.println("Watchdog card NOT detected!");
    return;
  }
  if (SET_TIME) {
    // year, month, day, hour, minute, second
    if (!wdt.writeRTC(2026, 1, 1, 12, 0, 0)) {
      Serial.println("Fail to set the RTC");
    }
  }
}

void loop() {
  uint16_t year;
  uint8_t month, day, hour, minute, second;

  if (!wdt.isAlive()) {
    return;
  }
  if (wdt.readRTC(&year, &month, &day, &hour, &minute, &second)) {
    Serial.print(year);
    Serial.print('-');
    print2(month);
    Serial.print('-');
    print2(day);
    Serial.print(' ');
    print2(hour);
    Serial.print(':');
    print2(minute);
    Serial.print(':');
    print2(second);
    Serial.println();
  } else {
    Serial.println("RTC not available on this card");
  }
  delay(1000);
}
