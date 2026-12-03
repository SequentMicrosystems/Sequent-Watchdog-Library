/*
  Watchdog example for Sequent Microsystems Super Watchdog with Battery Backup HAT
    -->https://github.com/SequentMicrosystems/Sequent-Watchdog-Library
    Requirements: Any arduino card with I2C, Super Watchdog HAT from Sequent Microsystems

    Method 1:
      Connect I2C bus, 5V and GND from Arduino card to the Super Watchdog HAT, pin map below
     SIGNAL  CONNECTOR    SIGNAL
      ---------------------------
           -- 1|O O| 2--  +5V
   I2C SDA -- 3|O O| 4--  +5V
   I2C SCL -- 5|O O| 6--  GND
           -- 7|O O| 8--
       GND -- 9|O O|10--
           --11|O O|12--
           --13|O O|14--  GND
           --15|O O|16--
           --17|O O|18--
           --19|O O|20--  GND
           --21|O O|22--
           --23|O O|24--
       GND --25|O O|26--
           --27|O O|28--
           --29|O O|30--  GND
           --31|O O|32--
           --33|O O|34--  GND
           --35|O O|36--
           --37|O O|38--
       GND --39|O O|40--

    Method 2:
    Use Sequent Microsystems Uno, Nano, Teensy, Feather, ESP32 Raspberry Pi Replacement Kit with your preferred arduino processor
    -->https://sequentmicrosystems.com/products/raspberry-pi-replacement-card

    Method 3:
     Use the Sequent Microsystems ESP32-Pi Raspberry Pi replacement connected directly to the Super Watchdog card.
     Set the board type to DOIT ESP32 DEVKIT V1: Tool >> Board >> ESP32 Arduino >> DOIT ESP32 DEVKIT V1
     -->https://sequentmicrosystems.com/products/esp32-pi-low-cost-replacement-for-raspberry-pi

    If wdtReload() is not called within the watchdog period, the card powers the host
    (your Arduino, when it is supplied from the HAT) off for the "off period", then back on.
*/
#include <SM_WDT.h>

SM_WDT wdt;

void setup() {
  Serial.begin(115200);
  delay(2000);

  if (!wdt.begin()) {
    Serial.println("Watchdog card NOT detected!");
    return;
  }
  Serial.println(wdt.isSuperWatchdog() ? "Super Watchdog detected" : "Watchdog detected");

  uint8_t major = 0, minor = 0;
  if (wdt.readFirmwareVersion(&major, &minor)) {
    Serial.print("Firmware ");
    Serial.print(major);
    Serial.print(".");
    Serial.println(minor);
  }

  wdt.wdtSetPeriod(60);       // reload at least every 60 s
  wdt.wdtSetOffPeriod(10);    // keep the host off for 10 s when it expires
  Serial.print("Period: ");
  Serial.print(wdt.wdtGetPeriod());
  Serial.print(" s, default period: ");
  Serial.print(wdt.wdtGetInitPeriod());
  Serial.print(" s, off period: ");
  Serial.print(wdt.wdtGetOffPeriod());
  Serial.print(" s, resets so far: ");
  Serial.println(wdt.wdtGetResetCount());
}

void loop() {
  if (wdt.isAlive()) {
    wdt.wdtReload();
    Serial.print("Reloaded, input voltage: ");
    Serial.print(wdt.readInputVoltage());
    Serial.print(" V, temperature: ");
    Serial.print(wdt.readTemperature());
    Serial.println(" C");
  }
  delay(20000);
}
