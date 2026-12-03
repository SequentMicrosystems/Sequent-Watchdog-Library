/*!
 * @file SM_WDT.h
 *
 * Designed specifically to work with the Sequent Microsystems
 * Super Watchdog with Battery Backup HAT for Raspberry Pi
 * (also sold as Multichemistry Watchdog)
 *
 * ----> https://sequentmicrosystems.com/products/super-watchdog-hat-with-battery-backup-for-raspberry-pi
 *
 *   This card uses I2C to communicate.
 *   Register map and behaviour ported from the wdt-rpi driver:
 *   https://github.com/SequentMicrosystems/wdt-rpi
 *
 *   Written for Sequent Microsystems
 *
 *   Software License Agreement (MIT License)
 *
 *  Copyright (c) 2026, Sequent Microsystems
 *
 */
#ifndef __SM_WDT__
#define __SM_WDT__

#include <Arduino.h>
#include <Wire.h>

#define SM_WDT_HW_ADD 0x30

#define SM_WDT_RELOAD_KEY 0xCA
#define SM_WDT_RESET_COUNT_KEY 0xBE
#define SM_WDT_RTC_SET_CMD 0xaa

#define SM_WDT_DEFAULT_PERIOD_MIN 11
#define SM_WDT_DEFAULT_PERIOD_MAX 64999
#define SM_WDT_DISABLE_PERIOD 65001
#define SM_WDT_PERIOD_MAX 0xffff

#define SM_WDT_MIN_POWER_OFF_INTERVAL 2UL
#define SM_WDT_MAX_POWER_OFF_INTERVAL (31UL * 24 * 3600) //one month

// Battery under voltage threshold limits in mV, see writeBatteryUVLO()
#define SM_WDT_BATTERY_UVLO_MIN 500
#define SM_WDT_BATTERY_UVLO_MAX 4000

// Charger chemistry selection range, see writeBatteryChemistry()
#define SM_WDT_CHEMISTRY_MAX 7

// Charge status values, see readChargeStatus()
#define SM_WDT_CHARGE_OFF 0
#define SM_WDT_CHARGE_COMPLETE 1
#define SM_WDT_CHARGING 2
#define SM_WDT_CHARGE_FAULT 3

enum
{
	SM_WDT_I2C_WDT_RELOAD_ADD = 0,
	SM_WDT_I2C_WDT_INTERVAL_SET_ADD,
	SM_WDT_I2C_WDT_INTERVAL_GET_ADD = 3,
	SM_WDT_I2C_WDT_INIT_INTERVAL_SET_ADD = 5,
	SM_WDT_I2C_WDT_INIT_INTERVAL_GET_ADD = 7,
	SM_WDT_I2C_WDT_RESET_COUNT_ADD = 9,
	SM_WDT_I2C_WDT_CLEAR_RESET_COUNT_ADD = 11,
	SM_WDT_I2C_5V_IN_ADD,
	SM_WDT_I2C_POWER_OFF_INTERVAL_SET_ADD = 14,
	SM_WDT_I2C_POWER_OFF_INTERVAL_GET_ADD = 18,
	SM_WDT_I2C_VBAT_ADD = 22,
	SM_WDT_I2C_5V_OUT_ADD = 24,
	SM_WDT_I2C_TEMP_ADD = 26,
	SM_WDT_I2C_CHARGE_STAT_ADD = 27,
	SM_WDT_I2C_POWER_OFF_ON_BATTERY_ADD,
	SM_WDT_I2C_POWER_SW_USAGE_ADD,
	SM_WDT_I2C_POWER_SW_STATUS_ADD,
	SM_WDT_I2C_RTC_YEAR_ADD,
	SM_WDT_I2C_RTC_MONTH_ADD,
	SM_WDT_I2C_RTC_DAY_ADD,
	SM_WDT_I2C_RTC_HOUR_ADD,
	SM_WDT_I2C_RTC_MINUTE_ADD,
	SM_WDT_I2C_RTC_SECOND_ADD,
	SM_WDT_I2C_RTC_SET_YEAR_ADD,
	SM_WDT_I2C_RTC_SET_MONTH_ADD,
	SM_WDT_I2C_RTC_SET_DAY_ADD,
	SM_WDT_I2C_RTC_SET_HOUR_ADD,
	SM_WDT_I2C_RTC_SET_MINUTE_ADD,
	SM_WDT_I2C_RTC_SET_SECOND_ADD,
	SM_WDT_I2C_RTC_CMD_ADD,
	SM_WDT_I2C_MEM_REVISION_HW_MAJOR_ADD,
	SM_WDT_I2C_MEM_REVISION_HW_MINOR_ADD,
	SM_WDT_I2C_MEM_REVISION_MAJOR_ADD,
	SM_WDT_I2C_MEM_REVISION_MINOR_ADD,
	SM_WDT_I2C_POWER_SW_INT_OUT,
	SM_WDT_I2C_STOP_CHARGE,
	SM_WDT_I2C_MULTI_CHEM_CARD,
	SM_WDT_I2C_SEL_CHEMESTRY,
	SM_WDT_I2C_CHARGE_END_MV, //two bytes in mV (charger end charge voltage)
	SM_WDT_I2C_BATTERY_UVLO = SM_WDT_I2C_CHARGE_END_MV + 2, // battery under voltage cutoff threshold

	SM_WDT_SLAVE_BUFF_SIZE
};

enum
{
	SM_WDT_BOARD_TYPE_WDT = 0,
	SM_WDT_BOARD_TYPE_SUPER_WDT,
};

/*!
 * @brief SM_WDT class
 */
class SM_WDT
{
public:
	/*!
	 * @brief Class constructor. The card has a fixed I2C address (0x30) and does not stack.
	 * @param wire - I2C bus to use (default Wire)
	 */
	SM_WDT(TwoWire *wire = &Wire);

	/*!
	 * @brief Check card presence by reading the board type register, as the RPi driver does.
	 * @param initWire - call wire->begin() first; pass false if you already
	 *        started the bus yourself (e.g. Wire.begin(sda, scl) on ESP32)
	 * @return Returns true if the card is detected
	 */
	bool begin(bool initWire = true);

	/*!
	 * @brief Return card existence status
	 * @return Returns true if the card is present
	 */
	bool isAlive();

	/*!
	 * @brief Tell if begin() found a Super Watchdog (with battery backup).
	 *        The battery and output voltages, charge status, repower on battery and
	 *        power button readings are available on the Super Watchdog only.
	 * @return true for a Super Watchdog, false for the plain watchdog or if not detected
	 */
	bool isSuperWatchdog();

	/*!
	 * @brief Reload the watchdog timer (must be called before the period expires)
	 * @return Returns true if successful
	 */
	bool wdtReload();

	/*!
	 * @brief Set the current watchdog period and reload the timer
	 * @param period - seconds [1..65535], 0 disables the watchdog
	 * @return Returns true if successful
	 */
	bool wdtSetPeriod(uint16_t period);

	/*!
	 * @brief Read the current watchdog period
	 * @return period in seconds or -1 on error
	 */
	long wdtGetPeriod();

	/*!
	 * @brief Set the default period, loaded by the watchdog after a reset
	 * @param period - seconds [11..64999]
	 * @return Returns true if successful
	 */
	bool wdtSetInitPeriod(uint16_t period);

	/*!
	 * @brief Read the default period
	 * @return period in seconds or -1 on error
	 */
	long wdtGetInitPeriod();

	/*!
	 * @brief Set how long the host stays powered off when the watchdog repowers it
	 * @param period - seconds [3..2678399] (more than 2 s, less than 31 days)
	 * @return Returns true if successful
	 */
	bool wdtSetOffPeriod(uint32_t period);

	/*!
	 * @brief Read the power off period
	 * @return period in seconds or -1 on error
	 */
	long wdtGetOffPeriod();

	/*!
	 * @brief Read how many times the watchdog has repowered the host
	 * @return reset count or -1 on error
	 */
	long wdtGetResetCount();

	/*!
	 * @brief Clear the watchdog reset counter
	 * @return Returns true if successful
	 */
	bool wdtClearResetCount();

	/*!
	 * @brief Read the main (input) supply voltage
	 * @return voltage in volts, negative on error
	 */
	float readInputVoltage();

	/*!
	 * @brief Read the voltage supplied to the host (Raspberry Pi 5V). Super Watchdog only.
	 * @return voltage in volts, negative on error
	 */
	float readOutputVoltage();

	/*!
	 * @brief Read the battery voltage. Super Watchdog only.
	 * @return voltage in volts, negative on error
	 */
	float readBatteryVoltage();

	/*!
	 * @brief Read the card CPU temperature
	 * @return temperature in degrees Celsius, -273 on error
	 */
	int readTemperature();

	/*!
	 * @brief Read the battery charger status. Super Watchdog only.
	 * @return SM_WDT_CHARGE_OFF, SM_WDT_CHARGE_COMPLETE, SM_WDT_CHARGING,
	 *         SM_WDT_CHARGE_FAULT, or -1 on error
	 */
	int readChargeStatus();

	/*!
	 * @brief Set if the watchdog powers the host back on while running on battery.
	 *        Needs a firmware that supports it.
	 * @param val - true: power back on when the main power is missing,
	 *        false: wait for the main power
	 * @return Returns true if successful
	 */
	bool writeRepowerOnBattery(bool val);

	/*!
	 * @brief Read the "repower on battery" setting. Super Watchdog only.
	 * @return 1 if the host is powered back on while on battery, 0 if not, -1 on error
	 */
	int readRepowerOnBattery();

	/*!
	 * @brief Enable or disable the power button. When enabled, its status can be read
	 *        and pushing it powers the host back on. Needs a firmware that supports it.
	 * @param val - true: enabled
	 * @return Returns true if successful
	 */
	bool writePowerButtonEnable(bool val);

	/*!
	 * @brief Read if the power button is enabled. Super Watchdog only.
	 * @return 1 if enabled, 0 if disabled, -1 on error
	 */
	int readPowerButtonEnable();

	/*!
	 * @brief Read if the power button has been pushed, then clear the flag
	 *        (as the RPi driver does). Super Watchdog only.
	 * @return 1 if pushed, 0 if not, -1 on error
	 */
	int readPowerButtonStatus();

	/*!
	 * @brief Clear the power button pushed flag without reading it
	 * @return Returns true if successful
	 */
	bool clearPowerButtonStatus();

	/*!
	 * @brief Enable or disable the interrupt output on a power button push.
	 *        Needs firmware version 3 or newer.
	 * @param val - true: enabled
	 * @return Returns true if successful
	 */
	bool writePowerButtonInterrupt(bool val);

	/*!
	 * @brief Read if the power button interrupt output is enabled.
	 *        Needs firmware version 3 or newer.
	 * @return 1 if enabled, 0 if disabled, -1 on error
	 */
	int readPowerButtonInterrupt();

	/*!
	 * @brief Prevent the battery from charging. Needs firmware version 3 or newer.
	 * @param val - true: charging blocked, false: charging allowed
	 * @return Returns true if successful
	 */
	bool writeBlockCharge(bool val);

	/*!
	 * @brief Read the RTC date and time
	 * @param year - pointer to store the year (2000..2255)
	 * @param month - pointer to store the month [1..12]
	 * @param day - pointer to store the day [1..31]
	 * @param hour - pointer to store the hour [0..23]
	 * @param minute - pointer to store the minute [0..59]
	 * @param second - pointer to store the second [0..59]
	 * @return Returns true if successful, false on error or if the card has no RTC
	 */
	bool readRTC(uint16_t *year, uint8_t *month, uint8_t *day, uint8_t *hour,
		uint8_t *minute, uint8_t *second);

	/*!
	 * @brief Set the RTC date and time. Needs a firmware that supports it.
	 * @param year - [2000..2255], or [0..255] for 2000..2255
	 * @param month - [1..12]
	 * @param day - [1..31]
	 * @param hour - [0..23]
	 * @param minute - [0..59]
	 * @param second - [0..59]
	 * @return Returns true if successful
	 */
	bool writeRTC(uint16_t year, uint8_t month, uint8_t day, uint8_t hour,
		uint8_t minute, uint8_t second);

	/*!
	 * @brief Read the card firmware version. Available from firmware version 3.
	 * @param major - pointer to store the major version
	 * @param minor - pointer to store the minor version
	 * @return Returns true if successful
	 */
	bool readFirmwareVersion(uint8_t *major, uint8_t *minor);

	/*!
	 * @brief Tell if the card is the Multichemistry version
	 * @return true for a Multichemistry card, false if not or on error
	 */
	bool isMultiChemistry();

	/*!
	 * @brief Select the battery charger chemistry (Multichemistry card only).
	 *        Check the resulting end of charge voltage with readChargeEndVoltage();
	 *        the RPi driver documents 5 as Li-Ion with 4.2V end of charge voltage.
	 * @param chemistry - [0..7]
	 * @return Returns true if successful
	 */
	bool writeBatteryChemistry(uint8_t chemistry);

	/*!
	 * @brief Read the charger end of charge voltage. Needs firmware version 5 or newer.
	 * @return voltage in mV or -1 on error
	 */
	long readChargeEndVoltage();

	/*!
	 * @brief Set the battery under voltage threshold (UVLO): below it the card cuts the power
	 * @param mV - threshold in mV [501..4000]
	 * @return Returns true if successful
	 */
	bool writeBatteryUVLO(uint16_t mV);

	/*!
	 * @brief Read the battery under voltage threshold. Needs firmware version 5 or newer.
	 * @return threshold in mV or -1 on error
	 */
	long readBatteryUVLO();

private:
	uint8_t _hwAdd;
	uint8_t _boardType;
	bool _detected;
	TwoWire *_wire;
	bool isSuperWdtCard();
	int readFwFlags();
	int readFwMajor();
	float readVoltage(uint8_t add);
	int writeBuff(uint8_t add, uint8_t *buff, uint8_t size);
	int readBuff(uint8_t add, uint8_t *buff, uint8_t size);
	int writeByte(uint8_t add, uint8_t value);
	int writeWord(uint8_t add, uint16_t value);
	int writeDWord(uint8_t add, uint32_t value);
	int readByte(uint8_t add, uint8_t *value);
	int readWord(uint8_t add, uint16_t *value);
	int readDWord(uint8_t add, uint32_t *value);
};

#endif //__SM_WDT__
