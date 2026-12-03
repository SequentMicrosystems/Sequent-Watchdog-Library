/*
  Power and battery example for Sequent Microsystems Super Watchdog with Battery Backup HAT
    -->https://github.com/SequentMicrosystems/Sequent-Watchdog-Library

  Prints the input, output and battery voltages, the charger status and the power
  button state, and tells the watchdog not to power the host back on while it runs
  on battery. See the watchdog example for the wiring options.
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
  if (!wdt.isSuperWatchdog()) {
    Serial.println("This example needs the Super Watchdog with battery backup");
    return;
  }
  if (!wdt.writeRepowerOnBattery(false)) {
    Serial.println("Repower on battery setting not available on this firmware");
  }
  wdt.writePowerButtonEnable(true);

  long uvlo = wdt.readBatteryUVLO();
  long endCharge = wdt.readChargeEndVoltage();
  if (uvlo >= 0 && endCharge >= 0) {
    Serial.print("Battery under voltage threshold: ");
    Serial.print(uvlo);
    Serial.print(" mV, end of charge voltage: ");
    Serial.print(endCharge);
    Serial.println(" mV");
  }
}

void loop() {
  if (!wdt.isSuperWatchdog()) {
    return;
  }
  Serial.print("Vin: ");
  Serial.print(wdt.readInputVoltage(), 3);
  Serial.print(" V, Vout: ");
  Serial.print(wdt.readOutputVoltage(), 3);
  Serial.print(" V, Vbat: ");
  Serial.print(wdt.readBatteryVoltage(), 3);
  Serial.print(" V, charger: ");
  switch (wdt.readChargeStatus()) {
    case SM_WDT_CHARGE_OFF: Serial.print("off"); break;
    case SM_WDT_CHARGE_COMPLETE: Serial.print("charge complete"); break;
    case SM_WDT_CHARGING: Serial.print("charging"); break;
    case SM_WDT_CHARGE_FAULT: Serial.print("fault"); break;
    default: Serial.print("error"); break;
  }
  Serial.println();
  if (wdt.readPowerButtonStatus() == 1) { // reading clears the flag
    Serial.println("Power button pushed");
  }
  wdt.wdtReload();
  delay(5000);
}
