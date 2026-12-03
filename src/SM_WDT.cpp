#include "SM_WDT.h"

#define SM_WDT_OK 0

SM_WDT::SM_WDT(TwoWire *wire)
{
	_hwAdd = SM_WDT_HW_ADD;
	_boardType = SM_WDT_BOARD_TYPE_WDT;
	_detected = false;
	_wire = wire;
}

bool SM_WDT::begin(bool initWire)
{
	uint8_t value = 0;

	if (initWire)
		_wire->begin();
	_detected = false;
	// reading the reload register returns the board type
	if (SM_WDT_OK != readByte(SM_WDT_I2C_WDT_RELOAD_ADD, &value))
		return false;
	_boardType = value;
	_detected = true;
	return true;
}

bool SM_WDT::isAlive()
{
	return _detected;
}

bool SM_WDT::isSuperWatchdog()
{
	return _detected && _boardType != SM_WDT_BOARD_TYPE_WDT;
}

// the RPi driver refuses these readings when the board type is BOARD_TYPE_WDT
bool SM_WDT::isSuperWdtCard()
{
	return _boardType != SM_WDT_BOARD_TYPE_WDT;
}

// firmware feature flags: high nibble of the charge status register
int SM_WDT::readFwFlags()
{
	uint8_t val = 0;

	if (SM_WDT_OK != readByte(SM_WDT_I2C_CHARGE_STAT_ADD, &val))
		return -1;
	return val & 0xf0;
}

int SM_WDT::readFwMajor()
{
	uint8_t val = 0;

	if (SM_WDT_OK != readByte(SM_WDT_I2C_MEM_REVISION_MAJOR_ADD, &val))
		return -1;
	return val;
}

bool SM_WDT::wdtReload()
{
	return SM_WDT_OK == writeByte(SM_WDT_I2C_WDT_RELOAD_ADD, SM_WDT_RELOAD_KEY);
}

bool SM_WDT::wdtSetPeriod(uint16_t period)
{
	if (period == 0)
		period = SM_WDT_DISABLE_PERIOD;
	return SM_WDT_OK == writeWord(SM_WDT_I2C_WDT_INTERVAL_SET_ADD, period);
}

long SM_WDT::wdtGetPeriod()
{
	uint16_t val = 0;

	if (SM_WDT_OK != readWord(SM_WDT_I2C_WDT_INTERVAL_GET_ADD, &val))
		return -1;
	return val;
}

bool SM_WDT::wdtSetInitPeriod(uint16_t period)
{
	if (period < SM_WDT_DEFAULT_PERIOD_MIN || period > SM_WDT_DEFAULT_PERIOD_MAX)
		return false;
	return SM_WDT_OK == writeWord(SM_WDT_I2C_WDT_INIT_INTERVAL_SET_ADD, period);
}

long SM_WDT::wdtGetInitPeriod()
{
	uint16_t val = 0;

	if (SM_WDT_OK != readWord(SM_WDT_I2C_WDT_INIT_INTERVAL_GET_ADD, &val))
		return -1;
	return val;
}

bool SM_WDT::wdtSetOffPeriod(uint32_t period)
{
	if (period <= SM_WDT_MIN_POWER_OFF_INTERVAL
		|| period >= SM_WDT_MAX_POWER_OFF_INTERVAL)
		return false;
	return SM_WDT_OK == writeDWord(SM_WDT_I2C_POWER_OFF_INTERVAL_SET_ADD, period);
}

long SM_WDT::wdtGetOffPeriod()
{
	uint32_t val = 0;

	if (SM_WDT_OK != readDWord(SM_WDT_I2C_POWER_OFF_INTERVAL_GET_ADD, &val))
		return -1;
	return (long)val;
}

long SM_WDT::wdtGetResetCount()
{
	uint16_t val = 0;

	if (SM_WDT_OK != readWord(SM_WDT_I2C_WDT_RESET_COUNT_ADD, &val))
		return -1;
	return val;
}

bool SM_WDT::wdtClearResetCount()
{
	// the RPi driver writes the key as a 16 bit value
	return SM_WDT_OK
		== writeWord(SM_WDT_I2C_WDT_CLEAR_RESET_COUNT_ADD, SM_WDT_RESET_COUNT_KEY);
}

// voltages are stored in mV
float SM_WDT::readVoltage(uint8_t add)
{
	uint16_t val = 0;

	if (SM_WDT_OK != readWord(add, &val))
		return -1;
	return val / 1000.0;
}

float SM_WDT::readInputVoltage()
{
	return readVoltage(SM_WDT_I2C_5V_IN_ADD);
}

float SM_WDT::readOutputVoltage()
{
	if (!isSuperWdtCard())
		return -1;
	return readVoltage(SM_WDT_I2C_5V_OUT_ADD);
}

float SM_WDT::readBatteryVoltage()
{
	if (!isSuperWdtCard())
		return -1;
	return readVoltage(SM_WDT_I2C_VBAT_ADD);
}

int SM_WDT::readTemperature()
{
	uint8_t val = 0;

	if (SM_WDT_OK != readByte(SM_WDT_I2C_TEMP_ADD, &val))
		return -273;
	return val;
}

int SM_WDT::readChargeStatus()
{
	uint8_t val = 0;

	if (!isSuperWdtCard())
		return -1;
	if (SM_WDT_OK != readByte(SM_WDT_I2C_CHARGE_STAT_ADD, &val))
		return -1;
	return val & 0x0f;
}

bool SM_WDT::writeRepowerOnBattery(bool val)
{
	int flags = readFwFlags();

	if (flags <= 0) // error or not available on this firmware
		return false;
	// the register holds "power off on battery": reverse logic
	return SM_WDT_OK == writeByte(SM_WDT_I2C_POWER_OFF_ON_BATTERY_ADD, val ? 0 : 1);
}

int SM_WDT::readRepowerOnBattery()
{
	uint8_t val = 0;
	int flags = 0;

	if (!isSuperWdtCard())
		return -1;
	flags = readFwFlags();
	if (flags <= 0)
		return -1;
	if (SM_WDT_OK != readByte(SM_WDT_I2C_POWER_OFF_ON_BATTERY_ADD, &val))
		return -1;
	return 0x01 & (~val);
}

bool SM_WDT::writePowerButtonEnable(bool val)
{
	int flags = readFwFlags();

	if (flags <= 0x10)
		return false;
	return SM_WDT_OK == writeByte(SM_WDT_I2C_POWER_SW_USAGE_ADD, val ? 1 : 0);
}

int SM_WDT::readPowerButtonEnable()
{
	uint8_t val = 0;

	if (!isSuperWdtCard())
		return -1;
	if (readFwFlags() <= 0x10)
		return -1;
	if (SM_WDT_OK != readByte(SM_WDT_I2C_POWER_SW_USAGE_ADD, &val))
		return -1;
	return val & 0x01;
}

int SM_WDT::readPowerButtonStatus()
{
	uint8_t val = 0;

	if (!isSuperWdtCard())
		return -1;
	if (readFwFlags() <= 0x10)
		return -1;
	if (SM_WDT_OK != readByte(SM_WDT_I2C_POWER_SW_STATUS_ADD, &val))
		return -1;
	writeByte(SM_WDT_I2C_POWER_SW_STATUS_ADD, 0);
	return val & 0x01;
}

bool SM_WDT::clearPowerButtonStatus()
{
	return SM_WDT_OK == writeByte(SM_WDT_I2C_POWER_SW_STATUS_ADD, 0);
}

bool SM_WDT::writePowerButtonInterrupt(bool val)
{
	if (readFwFlags() <= 0x10)
		return false;
	if (readFwMajor() < 3)
		return false;
	return SM_WDT_OK == writeByte(SM_WDT_I2C_POWER_SW_INT_OUT, val ? 1 : 0);
}

int SM_WDT::readPowerButtonInterrupt()
{
	uint8_t val = 0;

	if (readFwMajor() < 3)
		return -1;
	if (SM_WDT_OK != readByte(SM_WDT_I2C_POWER_SW_INT_OUT, &val))
		return -1;
	return val;
}

bool SM_WDT::writeBlockCharge(bool val)
{
	if (readFwFlags() <= 0x10)
		return false;
	if (readFwMajor() < 3)
		return false;
	return SM_WDT_OK == writeByte(SM_WDT_I2C_STOP_CHARGE, val ? 1 : 0);
}

bool SM_WDT::readRTC(uint16_t *year, uint8_t *month, uint8_t *day,
	uint8_t *hour, uint8_t *minute, uint8_t *second)
{
	uint8_t buff[6];

	if (year == NULL || month == NULL || day == NULL || hour == NULL
		|| minute == NULL || second == NULL)
		return false;
	if (SM_WDT_OK != readBuff(SM_WDT_I2C_RTC_YEAR_ADD, buff, 6))
		return false;
	// same plausibility check as the RPi driver: no RTC on this hardware version
	if (buff[0] < 10 || buff[1] > 12 || buff[1] == 0 || buff[2] > 31
		|| buff[2] == 0)
		return false;
	*year = 2000 + buff[0];
	*month = buff[1];
	*day = buff[2];
	*hour = buff[3];
	*minute = buff[4];
	*second = buff[5];
	return true;
}

bool SM_WDT::writeRTC(uint16_t year, uint8_t month, uint8_t day, uint8_t hour,
	uint8_t minute, uint8_t second)
{
	uint8_t buff[7];

	if (readFwFlags() <= 0x10)
		return false;
	if (year < 2000)
		year += 2000;
	if (month < 1 || month > 12 || day < 1 || day > 31 || year < 2000
		|| year > 2255 || hour > 23 || minute > 59 || second > 59)
		return false;
	buff[0] = (uint8_t)(year - 2000);
	buff[1] = month;
	buff[2] = day;
	buff[3] = hour;
	buff[4] = minute;
	buff[5] = second;
	buff[6] = SM_WDT_RTC_SET_CMD;
	return SM_WDT_OK == writeBuff(SM_WDT_I2C_RTC_SET_YEAR_ADD, buff, 7);
}

bool SM_WDT::readFirmwareVersion(uint8_t *major, uint8_t *minor)
{
	uint8_t buff[2];

	if (major == NULL || minor == NULL)
		return false;
	if (SM_WDT_OK != readBuff(SM_WDT_I2C_MEM_REVISION_MAJOR_ADD, buff, 2))
		return false;
	if (buff[0] < 3) // not available on older firmware
		return false;
	*major = buff[0];
	*minor = buff[1];
	return true;
}

bool SM_WDT::isMultiChemistry()
{
	uint8_t val = 0;

	if (SM_WDT_OK != readByte(SM_WDT_I2C_MULTI_CHEM_CARD, &val))
		return false;
	return val >= 1;
}

bool SM_WDT::writeBatteryChemistry(uint8_t chemistry)
{
	if (!isMultiChemistry())
		return false;
	if (chemistry > SM_WDT_CHEMISTRY_MAX)
		return false;
	return SM_WDT_OK == writeByte(SM_WDT_I2C_SEL_CHEMESTRY, chemistry);
}

long SM_WDT::readChargeEndVoltage()
{
	uint16_t val = 0;

	if (readFwMajor() < 5)
		return -1;
	if (SM_WDT_OK != readWord(SM_WDT_I2C_CHARGE_END_MV, &val))
		return -1;
	return val;
}

bool SM_WDT::writeBatteryUVLO(uint16_t mV)
{
	if (mV <= SM_WDT_BATTERY_UVLO_MIN || mV > SM_WDT_BATTERY_UVLO_MAX)
		return false;
	return SM_WDT_OK == writeWord(SM_WDT_I2C_BATTERY_UVLO, mV);
}

long SM_WDT::readBatteryUVLO()
{
	uint16_t val = 0;

	if (readFwMajor() < 5)
		return -1;
	if (SM_WDT_OK != readWord(SM_WDT_I2C_BATTERY_UVLO, &val))
		return -1;
	return val;
}

/*
 ***************** I2C access functions ****************************
 * Multi-byte values are little endian, as on the card.
 */
int SM_WDT::writeBuff(uint8_t add, uint8_t *buff, uint8_t size)
{
	_wire->beginTransmission(_hwAdd);
	_wire->write(add);
	for (uint8_t i = 0; i < size; i++)
		_wire->write(buff[i]);
	return _wire->endTransmission();
}

int SM_WDT::readBuff(uint8_t add, uint8_t *buff, uint8_t size)
{
	if (buff == NULL)
		return -1;
	_wire->beginTransmission(_hwAdd);
	_wire->write(add);
	if (_wire->endTransmission() != 0)
		return -1;
	_wire->requestFrom(_hwAdd, size);
	if (_wire->available() < size)
		return -1;
	for (uint8_t i = 0; i < size; i++)
		buff[i] = _wire->read();
	return 0;
}

int SM_WDT::writeByte(uint8_t add, uint8_t value)
{
	return writeBuff(add, &value, 1);
}

int SM_WDT::writeWord(uint8_t add, uint16_t value)
{
	uint8_t buff[2];

	buff[0] = (uint8_t)(value & 0xff);
	buff[1] = (uint8_t)(value >> 8);
	return writeBuff(add, buff, 2);
}

int SM_WDT::writeDWord(uint8_t add, uint32_t value)
{
	uint8_t buff[4];

	for (uint8_t i = 0; i < 4; i++)
		buff[i] = (uint8_t)((value >> (8 * i)) & 0xff);
	return writeBuff(add, buff, 4);
}

int SM_WDT::readByte(uint8_t add, uint8_t *value)
{
	return readBuff(add, value, 1);
}

int SM_WDT::readWord(uint8_t add, uint16_t *value)
{
	uint8_t buff[2];

	if (value == NULL)
		return -1;
	if (0 != readBuff(add, buff, 2))
		return -1;
	*value = (uint16_t)buff[0] | ((uint16_t)buff[1] << 8);
	return 0;
}

int SM_WDT::readDWord(uint8_t add, uint32_t *value)
{
	uint8_t buff[4];

	if (value == NULL)
		return -1;
	if (0 != readBuff(add, buff, 4))
		return -1;
	*value = (uint32_t)buff[0] | ((uint32_t)buff[1] << 8)
		| ((uint32_t)buff[2] << 16) | ((uint32_t)buff[3] << 24);
	return 0;
}
