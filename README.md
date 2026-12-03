# Sequent-Watchdog-Library
Arduino library for Sequent Microsystems [Super Watchdog with Battery Backup HAT for Raspberry Pi](https://sequentmicrosystems.com/products/super-watchdog-hat-with-battery-backup-for-raspberry-pi), also sold as Multichemistry Watchdog.

The register map and behaviour are ported from the card's Raspberry Pi driver, [wdt-rpi](https://github.com/SequentMicrosystems/wdt-rpi).

The card has a fixed I2C address (0x30), so the constructor takes no stack level. Some functions need a recent card firmware; they return an error on older firmware, as the RPi driver does.

## Install
### Library manager
Go to **Tools**>>**Manage Libraries..** menu and search for *SM_WDT* and click install
### Manual install
To download click <>Code > [Download ZIP](https://github.com/SequentMicrosystems/Sequent-Watchdog-Library/archive/refs/heads/main.zip) button from the main [page](https://github.com/SequentMicrosystems/Sequent-Watchdog-Library), rename the uncompressed folder to "SM_WDT"
and copy to the libraries subdirectory of your sketchbook directory ("This PC > Documents > Arduino > libraries" for a Windows PC
 or "Home > arduino > libraries" on Linux PC). Now launch the Arduino environment. If you open the Sketch > Include Library menu, you should see SM_WDT inside.
 The library will be compiled with sketches that use it. Open an arduino sketch, go to File > Examples > SM_WDT > and choose your example to run.

## Usage
There are three ways to control the Super Watchdog HAT from the Arduino environment.

### Method 1: Using any Arduino controller
You can use this method with any Arduino card with an I2C port by connecting I2C-SDA, I2C-SCL, +5V and GND, as shown in the following table.

| SIGNAL | PIN# |CONN| PIN# | SIGNAL|
|---|---|---|---|---|
| | --1 | O - O | 2-- |  +5V |
| I2C-SDA | --3| O - O | 4-- |  +5V |
| I2C-SCL |-- 5|O - O| 6--|  GND |
|  |-- 7|O - O| 8--||
| GND |-- 9|O - O|10--||
| |--11|O - O|12--||
| |--13|O - O|14--| GND|
| |--15|O - O|16--||
||--17|O - O|18--||
||--19|O - O|20--|  GND|
||--21|O - O|22--||
||--23|O - O|24--||
|GND |--25|O - O|26--||
||--27|O - O|28--||
||--29|O - O|30--|  GND|
||--31|O - O|32--||
||--33|O - O|34--|  GND|
||--35|O - O|36--||
||--37|O - O|38--||
|GND |--39|O - O|40--||

### Method 2: Using the SM Arduino Raspberry Pi Replacement Kit
Sequent Microsystems [Arduino Uno, Nano, Teensy, Feather or ESP32 Raspberry Pi Replacement Kit](https://sequentmicrosystems.com/products/raspberry-pi-replacement-card) is an inexpensive adapter which can be used to control any of our HATs using Uno, Nano, Teensy, Feather or ESP32. Plug the Super Watchdog HAT into the 40 pin connector of the adapter and write your Arduino software.

### Method 3: Using the SM ESP32-Pi Raspberry Pi Alternative Card
ESP32-Pi is a Raspberry Pi alternate solution that can directly control the Super Watchdog HAT.
In your sketchbook set the board type to DOIT ESP32 DEVKIT V1: Tool >> Board >> ESP32 Arduino >> DOIT ESP32 DEVKIT V1

If you start the I2C bus yourself (for example `Wire.begin(sda, scl)` on an ESP32), call `wdt.begin(false)` so the library does not restart it.

## Examples
- **watchdog**: set the watchdog periods, reload the watchdog, read the reset counter, input voltage and temperature.
- **battery**: voltages, charger status, power button, repower on battery, under voltage threshold and end of charge voltage.
- **rtc**: read and set the card real time clock.

## Functions prototypes
```C++
SM_WDT(TwoWire *wire = &Wire);
bool begin(bool initWire = true);  // detect the card, returns true if found
bool isAlive();                    // card detected by begin()
bool isSuperWatchdog();            // Super Watchdog with battery backup

// Watchdog (all periods in seconds)
bool wdtReload();
bool wdtSetPeriod(uint16_t period);      // [1..65535], 0 disables the watchdog
long wdtGetPeriod();
bool wdtSetInitPeriod(uint16_t period);  // default period loaded after reset [11..64999]
long wdtGetInitPeriod();
bool wdtSetOffPeriod(uint32_t period);   // host power off time [3..2678399]
long wdtGetOffPeriod();
long wdtGetResetCount();
bool wdtClearResetCount();

// Power and battery readings; "Super" = Super Watchdog only
float readInputVoltage();          // volts, negative on error
float readOutputVoltage();         // volts supplied to the host, Super
float readBatteryVoltage();        // volts, Super
int readTemperature();             // degrees Celsius, -273 on error
int readChargeStatus();            // SM_WDT_CHARGE_OFF / _COMPLETE / SM_WDT_CHARGING / SM_WDT_CHARGE_FAULT, Super

// Power control
bool writeRepowerOnBattery(bool val);    // power the host back on while on battery
int readRepowerOnBattery();              // Super
bool writePowerButtonEnable(bool val);
int readPowerButtonEnable();             // Super
int readPowerButtonStatus();             // 1 = pushed; reading clears the flag, Super
bool clearPowerButtonStatus();
bool writePowerButtonInterrupt(bool val); // interrupt output on button push, firmware 3+
int readPowerButtonInterrupt();          // firmware 3+
bool writeBlockCharge(bool val);         // true = prevent charging, firmware 3+

// RTC
bool readRTC(uint16_t *year, uint8_t *month, uint8_t *day, uint8_t *hour, uint8_t *minute, uint8_t *second);
bool writeRTC(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);

// Battery settings
bool isMultiChemistry();
bool writeBatteryChemistry(uint8_t chemistry); // [0..7], Multichemistry card only
long readChargeEndVoltage();             // mV, firmware 5+
bool writeBatteryUVLO(uint16_t mV);      // battery under voltage threshold [501..4000] mV
long readBatteryUVLO();                  // mV, firmware 5+

// Board info
bool readFirmwareVersion(uint8_t *major, uint8_t *minor); // firmware 3+
```
