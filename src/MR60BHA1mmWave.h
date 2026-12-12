#pragma once

///////////////////////////////////////////////////////////////////////////////
// Arduino Library for MicRadar R60ABD1 and Seeed Studio MR60BHA1 60GHz 
// mmWave Sensors for Presence, Breathing, Heartbeat and Sleep Monitoring
// Copyright (C) https://muman.ch + https://github.com/mumanchu, 2026.12.12
// If you re-use this software, please include the above copyright notice
// Released under the terms of the BSD 3-Clause License
// 
// For details see github repository
// https://github.com/mumanchu/MR60BHA1mmWave

// Standard definitions, no need for uint16_t etc
typedef unsigned int uint;		// 16 or 32 bits, code should work for both
typedef unsigned long ulong;	// always 32 bits
typedef unsigned short ushort;	// always 16 bits

// For debug output
#ifdef DEBUG
#ifndef SERIAL_MONITOR
#define SERIAL_MONITOR Serial
#endif
#define MR60BHA1_LOGERROR(s) \
	{ SERIAL_MONITOR.print("Error: "); SERIAL_MONITOR.println(s); SERIAL_MONITOR.flush(); }
#define MR60BHA1_ASSERT(b)  \
	if (!(b)) { MR60BHA1_LOGERROR("ASSERT failed"); return false; }
// Hexadecimal message logging
void mr60bLogMsg(bool tx, const byte* msg, uint msglen)
{
	SERIAL_MONITOR.print(tx ? ">>> " : "<<< ");
	char hex[5];
	for (uint i = 0; i < msglen; ++i) {
		sprintf(hex, "%02X ", msg[i]);
		SERIAL_MONITOR.print(hex);
	}
	SERIAL_MONITOR.println();
	SERIAL_MONITOR.flush();
}
#define MR60BHA1_LOGMSG(tx, msg, msglen) mr60bLogMsg(tx, msg, msglen)
#define MR60BHA1_LOG(s) { SERIAL_MONITOR.println(s); SERIAL_MONITOR.flush(); }
#else
#define MR60BHA1_ASSERT(b)
#define MR60BHA1_LOGERROR(s)
#define MR60BHA1_LOGMSG(tx, msg, msglen)
#define MR60BHA1_LOG(s)
#endif


class MR60BHA1mmWave
{
public:
	char firmwareVersion[16];	// use these if there are differences in the protocol
	byte protocolVersion;
	ulong lastResponseTime;		// time of last response message, including 'heartbeat'

	// Use 1-byte structure member packing to optimize memory use
	#pragma pack(push)
	#pragma pack(1)

	// All the configurable data, for getConfiguration() and setConfiguration()
	struct Configuration
	{
		byte presenceMonitoringEnabled;		// 1=enabled, 0=disabled
		byte heartbeatMonitoringEnabled;	// 1=enabled, 0=disabled
		byte breathingMonitoringEnabled;	// 1=enabled, 0=disabled
		byte sleepMonitoringEnabled;		// 1=enabled, 0=disabled
		byte sleepReportingMode;			// 0=real-time, 1=at end of sleep state
		byte endOfSleepDelay;				// 5..120 minutes
		byte slowBreathingThreshold;		// 10..20
		byte abnormalSleepMovementMonitoringEnabled; // 1=enabled, 0=disabled
		byte abnormalSleepMovementSensitivity;	// 0=low, 1=medium, 2=high
		byte nobodySleepingMonitoringEnabled;	// 1=enabled, 0=disabled
		byte nobodySleepingDelay;			// 30..180 minutes in steps of 10
	};

	// This data is reported every 10 minutes when in "real-time sleep status 
	// reporting mode", see 'setSleepReportingMode()'
	// note: struct byte layout is exactly the same as the report message data
	struct SleepStatusReport
	{
		byte occupiedState;			// 1=occupied, 0=unoccupied 
		byte sleepState;			// 0=deep sleep, 1=light sleep, 2=awake, 3=none (*)
		byte averageBreaths;		// average breaths per minute over 10 minutes
		byte averageHeartRate;		// average heartrate betper-per-minute over 10 mins
		byte numberOfTurns;			// 0..255, number of turn-overs in 10 minutes
		byte percentLargeMovements;	// large movements over 10 minutes, 0..100%
		byte percentSmallMovements;	// small movements over 10 minutes, 0..100%
		byte breathingPauses;		// sleep apnea count, no. of pauses over 10 mins
	};

	// This data is reported when the sensor detemines the "sleep period" is over
	// note: struct byte layout is exactly the same as the report message data
	struct SleepStatisticsReport
	{
		byte sleepScore;			// sleep quality score, 0..100
		ushort minutesOfSleep;		// 0..65535 (0..1092 hours!)
		byte percentAwake;			// 0..100%
		byte percentLightSleep;		// 0..100%
		byte percentDeepSleep;		// 0..100%
		byte minutesOutOfBed;		// during sleep process
		byte numberOfTimesOutOfBed;	// max. 255, should be enough
		byte numberOfTurns;			// number of turn-overs
		byte averageBreaths;		// typically max. 30
		byte averageHeartRate;		// typically max. 120
		byte breathingPauses;		// no. of pauses in 10 minutes, apnea count
	};

	// This structure holds all the sensor's data from the report messages
	// [xxx] indicates when it is reported, e.g. [1s], [10mins], [on change], ...
	struct MR60BHA1Properties
	{
		// Presence Monitoring
		byte outOfBoundsState;		// 1=out of bounds, 0=in range [on change]
		byte occupiedState;			// 1=occupied, 0=unoccupied [on change]
		byte movementState;			// 0=none, 1=stationary, 2=active [on change]
		byte movementAmplitude;		// 0..100 [1s]
		ushort distance;			// 0..65535 cm [2s]
		ushort x, y, z;				// three axis orientation [2s]

		// Heart Monitoring
		byte heartRate;				// beats-per-minute, 0..100 [3s]
		byte heartRateWaveform[5];	// (**) [1s]

		// Breathing Monitoring (respiration)
		byte breathingState;		// 1=normal, 2=fast, 3=slow, 4=none [on change]
		byte breathingRate;			// breaths-per-minute, 0..25 [3s]
		byte breathingWaveform[5];	// (**) [1s]

		// Sleep Monitoring
		byte bedState;				// 0=bed empty, 1=bed occupied, 2=none(*) [on change]
		byte sleepState;			// 0=deep sleep, 1=light sleep, 2=awake, 3=none(*) [10mins]
		ushort awakeTime;			// 0..65535 minutes (0..1092 hours) [10mins]
		ushort lightSleepTime;		// 0..65535 minutes [10mins]
		ushort deepSleepTime;		// 0..65535 minutes [10mins]
		byte sleepScore;			// 0..100 [end sleep]
		byte sleepQuality;			// 0=none, 1=high quality, 2=medium, 3=poor [end sleep]
		byte abnormalSleepMovementState;	// 0=unknown, 1=normal, 2=abnormal (distress) [on change]
		byte abnormalSleepPeriod;	// 0=<4 hours, 1=>12 hours, 2=nobody slept, 3=none [end sleep]
		byte nobodySleepingState;	// 0=unknown, 1=normal, 2=abnormal (nobody sleeping) [on change]

		// Data from the two multi-value sleep report messages
		SleepStatusReport sleepStatusReport;			// [10mins]
		SleepStatisticsReport sleepStatisticsReport;	// [end sleep]
	};
	// Notes
	// (*) set to 'none' when real-time data transfer mode is ON
	// (**) 5 values over 1 second, 0..255 = -128..0..+127, center value 128 = 0

	#pragma pack(pop)	/* back to default structure member packing */

	// This structure holds all the data from the polled report messages
	MR60BHA1Properties properties;

	// Methods
	bool begin(Stream* stream);
	bool getProductInformation(char* productModel, char* productId,
		char* hardwareModel, char* firmwareVersion, byte* protocolVersion);
	bool reset();
	bool isAlive();

	// Configuration
	// note: the configuration is saved in nonvolatile memory, there's
	// configure it every time in setup(), do it once only if needed

	bool getConfiguration(Configuration* config);
	bool setConfiguration(const Configuration config);
	bool setPresenceMonitoringEnabled(byte enabled);
	bool getPresenceMonitoringEnabled(byte* enabled);
	bool setHeartbeatMonitoringEnabled(byte enabled);
	bool getHeartbeatMonitoringEnabled(byte* enabled);
	bool setBreathingMonitoringEnabled(byte enabled);
	bool getBreathingMonitoringEnabled(byte* enabled);
	bool setSleepMonitoringEnabled(byte enabled);
	bool getSleepMonitoringEnabled(byte* enabled);
	bool setSleepReportingMode(byte mode);
	bool getSleepReportingMode(byte* mode);
	bool setEndOfSleepDelay(byte endSleepDelay);
	bool getEndOfSleepDelay(byte* endSleepDelay);
	bool setSlowBreathingThreshold(byte threshold);
	bool getSlowBreathingThreshold(byte* threshold);
	bool setAbnormalSleepMovementMonitoringEnabled(byte enabled);
	bool getAbnormalSleepMovementMonitoringEnabled(byte* enabled);
	bool setAbnormalSleepMovementSensitivity(byte sensitivity);
	bool getAbnormalSleepMovementSensitivity(byte* sensitivity);
	bool getAbnormalSleepMovementState(byte* state);
	bool setNobodySleepingMonitoringEnabled(byte enabled);
	bool getNobodySleepingMonitoringEnabled(byte* enabled);
	bool setNobodySleepingDelay(byte nobodySleepingDelay);
	bool getNobodySleepingDelay(byte* nobodySleepingDelay);
	bool getNobodySleepingState(byte* nobodySleepingState);

	// Use these to read data if not processing the report messages
	// note: these do not update the value in 'properties' unless the
	// value is referenced by the parameter pointer,
	// e.g. getOutOfBoundsState(&properties.outOfBoundsState);

	bool getOutOfBoundsState(byte* outOfBoundsState);
	bool getOccupiedState(byte* occupiedState);
	bool getMovementState(byte* movementState);
	bool getMovementAmplitude(byte* movementAmplitude);
	bool getDistance(ushort* distance);
	bool getOrientation(ushort* x, ushort* y, ushort* z);
	bool getHeartRate(byte* heartRate);
	bool getHeartRateWaveform(byte* heartRateWaveform /*[5]*/);
	bool getBreathingState(byte* breathingState);
	bool getBreathingRate(byte* breathingRate);
	bool getBreathingWaveform(byte* breathingWaveform /*[5]*/);
	bool getBedState(byte* bedState);
	bool getSleepState(byte* sleepState);
	bool getAwakeTime(ushort* awakeTime);
	bool getLightSleepTime(ushort* lightSleepTime);
	bool getDeepSleepTime(ushort* deepSleepTime);
	bool getSleepScore(byte* sleepScore);
	bool getSleepQuality(byte* sleepQuality);
	bool getAbnormalSleepPeriod(byte* abnormalSleepPeriod);
	bool getSleepStatusReport(SleepStatusReport* report);
	bool getSleepStatisticsReport(SleepStatisticsReport* report);

	// Message processing
	virtual bool processReportMessage(uint* messageId);
	bool receiveNextMessage(const byte* cmdMsg = NULL);

protected:
	Stream* stream;
	// maintained by receiveNextMessage() state machine
	byte rxMsg[32];
	uint rxMsgLen;
	uint rxDataLen;
	int rxState;
	uint rxIndex;
	uint rxLen;

	// These can be overridden in a derived class for special message handling
	virtual bool presenceReport();
	virtual bool heartbeatReport();
	virtual bool breathingReport();
	virtual bool sleepReport();

	ushort getShort(uint ix) { return (rxMsg[ix] << 8) + rxMsg[ix + 1]; }
	bool getInitComplete(bool* initComplete);
	bool sendMessageAndGetResponse(byte control, byte command,
		const byte* data, uint datalen);
	byte checksumMsg(const byte* msg, uint msglen);
	bool readBytes(byte control, byte command, byte* data, byte datalen);
	bool readShort(byte control, byte command, ushort* value);
	bool readByte(byte control, byte command, byte* value);
	bool writeByte(byte control, byte command, byte value);
};


// Initialize the mmWave sensor
bool MR60BHA1mmWave::begin(Stream* stream)
{
	this->stream = stream;
	lastResponseTime = 0;
	memset(&properties, 0, sizeof(MR60BHA1Properties));

	/*
	// uncomment to show the startup messages
	// this must be called within 500ms of power-up!
	while (1) {
		if (receiveNextMessage()) {
			//Serial.printf("%lu\n\r", millis());
			uint messageId;
			processReportMessage(&messageId);
		}
	}
	*/

	// sensor needs about 5s after power-up before it can receive messages?
	while (millis() <= 5000)
		yield();

	// even then, the 1st message gets no response
	// (due to the 1-second response timeout, this will do up to 5 retries)
	ulong t = millis();
	while (!isAlive()) {
		if ((millis() - t) > 5000) {
			MR60BHA1_LOGERROR("no response");
			return false;
		}
	}

	// get the fw and protocol versions
	return getProductInformation(NULL, NULL, NULL, 
		firmwareVersion, &protocolVersion);
}

// "Heartbeat packet inquiry"
inline bool MR60BHA1mmWave::isAlive()
{
	byte b;
	return readByte(0x01, 0x80, &b) && b == 0x0F;
}

// Read the board's model and version information 
// Each char* buffer MUST be 15 + NUL [16] bytes long, e.g. 
// 
//   char productModel[16], productId[16], hardwareModel[16], firmwareVersion[16];
//   byte protocolVersion;
//   bool ok = getProductInformation(productModel, productId, hardwareModel, 
//       firmwareVersion, &protocolVersion);
// 
// Pointers can be NULL if the data is not needed, e.g.
//   getProductInformation(productModel, NULL, hardwareModel, NULL, NULL);
// 
bool MR60BHA1mmWave::getProductInformation(char* productModel /*all [16]*/,
	char* productId, char* hardwareModel, char* firmwareVersion,
	byte* protocolVersion)
{
	if (productModel)
		*productModel = '\0';
	if (productId)
		*productId = '\0';
	if (hardwareModel)
		*hardwareModel = '\0';
	if (firmwareVersion)
		*firmwareVersion = '\0';
	if (protocolVersion)
		*protocolVersion = 0;

	// loop to send several commands
	// product model = 0xA1
	// product id = 0xA2
	// hardware model = 0xA3
	// firmware version = 0xA4
	// protocol version = 0xA5
	for (uint cmd = 0xA1; cmd <= 0xA5; ++cmd) {
		char* dest = NULL;
		switch (cmd) {
		case 0xA1:
			dest = productModel;
			break;
		case 0xA2:
			dest = productId;
			break;
		case 0xA3:
			dest = hardwareModel;
			break;
		case 0xA4:
			dest = firmwareVersion;
			break;
		case 0xA5:			// protocol version
			if (protocolVersion == NULL)
				break;		// not needed, all done
		}
		// skip the data we don't need
		if (dest == NULL && cmd != 0xA5)
			continue;

		const byte data = 0x0F;
		if (!sendMessageAndGetResponse(0x02, cmd, &data, 1))
			return false;
		if (rxMsg[3] != cmd) {
			MR60BHA1_LOGERROR("wrong response");
			return false;
		}
		// protocol version is a binary value (the rest are strings)
		if (cmd == 0xA5) {
			*protocolVersion = rxMsg[6];
			break;			// all done
		}
		// strings, max 15 characters + NUL
		if (rxDataLen > 15) {
			rxDataLen = 15;
			// no error if it really is 15 characters
			if (rxMsg[6 + 15] != 0x00)
				MR60BHA1_LOGERROR("product info truncated");
		}
		strncpy(dest, (char*)(rxMsg + 6), rxDataLen);
		dest[rxDataLen] = '\0';
	}
	return true;
}

// Reset the module and wait until it's ready to continue
// calls getInitComplete() for polling, normally takes just over 2 seconds
// (I'm not sure what it does, it's not described in the documentation)
bool MR60BHA1mmWave::reset()
{
	const byte data = 0x0F;
	if (!sendMessageAndGetResponse(0x01, 0x02, &data, 1))
		return false;
	delay(2000);
	// wait for init complete, with max. 5 retries = additional 5s timeout
	for (uint retries = 0; retries < 5; ++retries) {
		bool initComplete;
		if (getInitComplete(&initComplete) && initComplete)
			return true;
	}
	MR60BHA1_LOGERROR("reset timeout");
	return false;
}

// Is initialization complete? 
// See also 'Initialization Complete' report message in processReportMessage().
// initComplete : true=complete, false=still initializing
bool MR60BHA1mmWave::getInitComplete(bool* initComplete)
{
	byte b;
	if (!readBytes(0x05, 0x81, &b, 1)) {
		*initComplete = false;
		return false;
	}
	// 1 = completed, 2 = not completed
	*initComplete = b == 0x01;
	return true;
}

// Configuration

bool MR60BHA1mmWave::setConfiguration(const Configuration config)
{
	if (!setPresenceMonitoringEnabled(config.presenceMonitoringEnabled))
		return false;
	if (!setHeartbeatMonitoringEnabled(config.heartbeatMonitoringEnabled))
		return false;
	if (!setBreathingMonitoringEnabled(config.breathingMonitoringEnabled))
		return false;
	if (!setSleepMonitoringEnabled(config.sleepMonitoringEnabled))
		return false;
	if (!setSleepReportingMode(config.sleepReportingMode))
		return false;
	if (!setEndOfSleepDelay(config.endOfSleepDelay))
		return false;
	if (!setSlowBreathingThreshold(config.slowBreathingThreshold))
		return false;
	if (!setAbnormalSleepMovementMonitoringEnabled(config.abnormalSleepMovementMonitoringEnabled))
		return false;
	if (!setAbnormalSleepMovementSensitivity(config.abnormalSleepMovementSensitivity))
		return false;
	if (!setNobodySleepingMonitoringEnabled(config.nobodySleepingMonitoringEnabled))
		return false;
	if (!setNobodySleepingDelay(config.nobodySleepingDelay))
		return false;
	return true;
}

bool MR60BHA1mmWave::getConfiguration(Configuration* config)
{
	memset(config, 0, sizeof(Configuration));
	bool ok = true;
	Configuration cfg;
	memset(&cfg, 0, sizeof(Configuration));

	ok &= getPresenceMonitoringEnabled(&cfg.presenceMonitoringEnabled);
	ok &= getHeartbeatMonitoringEnabled(&cfg.heartbeatMonitoringEnabled);
	ok &= getBreathingMonitoringEnabled(&cfg.breathingMonitoringEnabled);
	ok &= getSleepMonitoringEnabled(&cfg.sleepMonitoringEnabled);
	ok &= getSleepReportingMode(&cfg.sleepReportingMode);
	ok &= getEndOfSleepDelay(&cfg.endOfSleepDelay);
	ok &= getSlowBreathingThreshold(&cfg.slowBreathingThreshold);
	ok &= getAbnormalSleepMovementMonitoringEnabled(&cfg.abnormalSleepMovementMonitoringEnabled);
	ok &= getAbnormalSleepMovementSensitivity(&cfg.abnormalSleepMovementSensitivity);
	ok &= getNobodySleepingMonitoringEnabled(&cfg.nobodySleepingMonitoringEnabled);
	ok &= getNobodySleepingDelay(&cfg.nobodySleepingDelay);

	memcpy(config, &cfg, sizeof(Configuration));
	return ok;
}

inline bool MR60BHA1mmWave::setPresenceMonitoringEnabled(byte enabled)
{
	return writeByte(0x80, 0x00, enabled);
}
inline bool MR60BHA1mmWave::setHeartbeatMonitoringEnabled(byte enabled)
{
	return writeByte(0x85, 0x00, enabled);
}
inline bool MR60BHA1mmWave::setBreathingMonitoringEnabled(byte enabled)
{
	return writeByte(0x81, 0x00, enabled);
}
inline bool MR60BHA1mmWave::setSleepMonitoringEnabled(byte enabled)
{
	return writeByte(0x84, 0x00, enabled);
}

inline bool MR60BHA1mmWave::getPresenceMonitoringEnabled(byte* enabled)
{
	return readByte(0x80, 0x80, enabled);
}
inline bool MR60BHA1mmWave::getHeartbeatMonitoringEnabled(byte* enabled)
{
	return readByte(0x85, 0x80, enabled);
}
inline bool MR60BHA1mmWave::getBreathingMonitoringEnabled(byte* enabled)
{
	return readByte(0x81, 0x80, enabled);
}
inline bool MR60BHA1mmWave::getSleepMonitoringEnabled(byte* enabled)
{
	return readByte(0x84, 0x80, enabled);
}

// Set Sleep Reporting Mode
// mode :
// 0 = Real-time sleep reporting mode,
// SleepStatusReport data is sent every 10 minutes.
// 1 = Sleep state transmission mode,
// SleepStatisticsReport data sent when sleep process is over.
inline bool MR60BHA1mmWave::setSleepReportingMode(byte mode)
{
	return writeByte(0x84, 0x0F, mode & 1);
}
inline bool MR60BHA1mmWave::getSleepReportingMode(byte* mode)
{
	return readByte(0x84, 0x8C, mode);
}

// Below this threshold, the 'breatingState' is set to 3=low
// threshold : 10..20
inline bool MR60BHA1mmWave::setSlowBreathingThreshold(byte threshold)
{
	return writeByte(0x84, 0x0B, threshold);
}
inline bool MR60BHA1mmWave::getSlowBreathingThreshold(byte* threshold)
{
	return readByte(0x84, 0x8B, threshold);
}

// "Abnormal Struggling" (translated from the Chinese 异常挣扎状态)
// We call it 'abnormal sleep movement'.
// Meaning: Safety alert feature that detects intense, erratic or 
// distress-related movements while a person is in bed, e.g.
// tossing-and-turning, agitated sleep, disturbed sleep
inline bool MR60BHA1mmWave::setAbnormalSleepMovementMonitoringEnabled(byte enabled)
{
	return writeByte(0x84, 0x13, enabled);
}
inline bool MR60BHA1mmWave::getAbnormalSleepMovementMonitoringEnabled(byte* enabled)
{
	return readByte(0x84, 0x93, enabled);
}
// abnormalSleepMovementState : 0=unknown, 1=normal, 2=abnormal (distress)
inline bool MR60BHA1mmWave::getAbnormalSleepMovementState(byte* state)
{
	return readByte(0x84, 0x91, state);
}
// 0=low, 1=medium, 2=high
inline bool MR60BHA1mmWave::setAbnormalSleepMovementSensitivity(byte sensitivity)
{
	MR60BHA1_ASSERT(sensitivity >= 1 && sensitivity <= 2);
	return writeByte(0x84, 0x1A, sensitivity);
}
inline bool MR60BHA1mmWave::getAbnormalSleepMovementSensitivity(byte* sensitivity)
{
	return readByte(0x84, 0x9A, sensitivity);
}

// "Timing duration setting in unoccupied situations"
// "Timing status query in unoccupied status"
// "Unoccupied timing status report switch setting"
// The descriptions from the manual are confusing, but they are grouped 
// under 'Sleep Monitoring', so I think this means the bed is unoccupied, 
// call it "nobody sleeping"
inline bool MR60BHA1mmWave::setNobodySleepingMonitoringEnabled(byte enabled)
{
	return writeByte(0x84, 0x14, enabled);
}
inline bool MR60BHA1mmWave::getNobodySleepingMonitoringEnabled(byte* enabled)
{
	return readByte(0x84, 0x94, enabled);
}
inline bool MR60BHA1mmWave::getNobodySleepingState(byte* nobodySleepingState)
{
	return readByte(0x84, 0x92, nobodySleepingState);
}
// nobodySleepingDelay = 30..180 minutes in steps of 10
inline bool MR60BHA1mmWave::setNobodySleepingDelay(byte nobodySleepingDelay)
{
	MR60BHA1_ASSERT(nobodySleepingDelay >= 30 && nobodySleepingDelay <= 180 &&
		nobodySleepingDelay % 10 == 0);
	return writeByte(0x84, 0x15, nobodySleepingDelay);
}
inline bool MR60BHA1mmWave::getNobodySleepingDelay(byte* nobodySleepingDelay)
{
	return readByte(0x84, 0x95, nobodySleepingDelay);
}

// Property Getters
// Most values already returned by the regular 'report' messages
// Note 1: 'byte' is used instead of 'bool' because 'bool' may be more than 
// one byte (int) on some systems, and we want to use readByte().
// Note 2: these do not update the value in 'properties' structure unless the
// value is referenced by the parameter pointer, e.g.
// sensor.getOutOfBoundsState(&sensor.properties.outOfBoundsState);

inline bool MR60BHA1mmWave::getOutOfBoundsState(byte* outOfBoundsState)
{
	return readByte(0x07, 0x87, outOfBoundsState);
}
inline bool MR60BHA1mmWave::getOccupiedState(byte* occupiedState)
{
	return readByte(0x80, 0x81, occupiedState);
}
inline bool MR60BHA1mmWave::getMovementState(byte* movementState)
{
	return readByte(0x80, 0x82, movementState);
}
inline bool MR60BHA1mmWave::getMovementAmplitude(byte* movementAmplitude)
{
	return readByte(0x80, 0x83, movementAmplitude);
}
inline bool MR60BHA1mmWave::getDistance(ushort* distance)
{
	return readShort(0x80, 0x84, distance);
}
bool MR60BHA1mmWave::getOrientation(ushort* x, ushort* y, ushort* z)
{
	byte data[6];
	bool ok = readBytes(0x80, 0x85, data, 6);
	*x = (rxMsg[6] << 8) + rxMsg[7];
	*y = (rxMsg[8] << 8) + rxMsg[9];
	*z = (rxMsg[10] << 8) + rxMsg[11];
	return ok;
}
inline bool MR60BHA1mmWave::getHeartRate(byte* heartRate)
{
	return readByte(0x85, 0x82, heartRate);
}
// byte* heartRateWaveform /*[5]*/
inline bool MR60BHA1mmWave::getHeartRateWaveform(byte* heartRateWaveform /*[5]*/)
{
	return readBytes(0x85, 0x85, heartRateWaveform, 5);
}
inline bool MR60BHA1mmWave::getBreathingState(byte* breathingState)
{
	return readByte(0x81, 0x81, breathingState);
}
inline bool MR60BHA1mmWave::getBreathingRate(byte* breathingRate)
{
	return readByte(0x81, 0x82, breathingRate);
}
// byte* breathingWaveform /*[5]*/
inline bool MR60BHA1mmWave::getBreathingWaveform(byte* breathingWaveform /*[5]*/)
{
	return readBytes(0x81, 0x85, breathingWaveform, 5);
}
inline bool MR60BHA1mmWave::getBedState(byte* bedState)
{
	return readByte(0x84, 0x81, bedState);
}
inline bool MR60BHA1mmWave::getSleepState(byte* sleepState)
{
	return readByte(0x84, 0x82, sleepState);
}
inline bool MR60BHA1mmWave::getAwakeTime(ushort* awakeTime)
{
	return readShort(0x84, 0x83, awakeTime);
}
inline bool MR60BHA1mmWave::getLightSleepTime(ushort* lightSleepTime)
{
	return readShort(0x84, 0x84, lightSleepTime);
}
inline bool MR60BHA1mmWave::getDeepSleepTime(ushort* deepSleepTime)
{
	return readShort(0x84, 0x85, deepSleepTime);
}
inline bool MR60BHA1mmWave::getSleepScore(byte* sleepScore)
{
	return readByte(0x84, 0x86, sleepScore);
}
inline bool MR60BHA1mmWave::getSleepQuality(byte* sleepQuality)
{
	return readByte(0x84, 0x90, sleepQuality);
}
inline bool MR60BHA1mmWave::getAbnormalSleepPeriod(byte* abnormalSleepPeriod)
{
	return readByte(0x84, 0x8E, abnormalSleepPeriod);
}

inline bool MR60BHA1mmWave::getSleepStatusReport(SleepStatusReport* report)
{
	MR60BHA1_ASSERT(sizeof(SleepStatusReport) == 8);
	byte command = 0x8D;	// V2.3=0x8D, V1.9=0x0C (same as report message)
	return readBytes(0x84, command, (byte*)report, 8);
}

bool MR60BHA1mmWave::getSleepStatisticsReport(SleepStatisticsReport* report)
{
	MR60BHA1_ASSERT(sizeof(SleepStatisticsReport) == 12);
	byte command = 0x8F;	// V2.3=0x8F, V1.9=0x0D (same as report message)
	if (!readBytes(0x84, command, (byte*)report, 12))
		return false;
	// 16-bit values are MS byte first, we need LS byte first
	ushort value = report->minutesOfSleep;
	report->minutesOfSleep = (value << 8) + (byte)(value >> 8);
	return true;
}

// "Stop sleeping state timing setting", cutoff minutes
// The delay before "end sleep" is recognised after the bed is empty. 
// endOfSleepDelay = 5..120 minutes
inline bool MR60BHA1mmWave::setEndOfSleepDelay(byte endOfSleepDelay)
{
	MR60BHA1_ASSERT(endOfSleepDelay >= 3 && endOfSleepDelay <= 180);
	return writeByte(0x84, 0x16, endOfSleepDelay);
}
inline bool MR60BHA1mmWave::getEndOfSleepDelay(byte* endOfSleepDelay)
{
	return readByte(0x84, 0x96, endOfSleepDelay);
}

// Parse a polled report message and update the associated values in the
// 'property' structure.
// Returns true if a full valid message was received, false if not.
// 'messageId' can be used to identify the message, see the values in the 
// switch statements, e.g. 0x8001 = occupiedState report.
bool MR60BHA1mmWave::processReportMessage(uint* messageId)
{
	byte control = rxMsg[2];
	byte command = rxMsg[3];
	if (messageId)
		*messageId = (control << 8) + command;

	if (rxDataLen == 1) {
		// "Heartbeat" packet, sent once a minute
		// (this indicates that the module is still alive, it has nothing 
		// to do with a person's heartbeat!)
		// note: we use 'lastReportTime' to detect sensor off line
		if (control == 0x01 && command == 0x01) {
			MR60BHA1_LOG("<still alive>");
			return true;
		}
		// Initialization complete, sent after a resetModule()
		// this is normally awaited in reset(), so we do nothing
		if (control == 0x05 && command == 0x01) {
			MR60BHA1_LOG("<init complete>");
			return true;
		}
		// Location out of bounds
		if (control == 0x07 && command == 0x07) {
			properties.outOfBoundsState = rxMsg[6] == 0;
			return true;
		}
	}

	// other report messages
	switch (control) {
	case 0x02:				// startup reports, 0x02 0x01..0x03
		return false;		// product information
	case 0x80:
		return presenceReport();
	case 0x81:
		return breathingReport();
	case 0x84:
		return sleepReport();
	case 0x85:
		return heartbeatReport();
	default:
		break;
	}
	MR60BHA1_LOGERROR("unknown report messsage");
	return false;
}

// control = 0x80
bool MR60BHA1mmWave::presenceReport()
{
	switch (rxMsg[3]) {		// command word
	case 0x00:				// startup report, presence monitoring state
		return false;
	case 0x01:				// existance, occupied/unoccupied
		if (rxDataLen != 1)
			break;
		properties.occupiedState = rxMsg[6] == 0;
		return true;
	case 0x02:				// movement, 0=none, 1=stationary, 2=active
		if (rxDataLen != 1)
			break;
		properties.movementState = rxMsg[6];
		return true;
	case 0x03:				// body movement, 0..100
		if (rxDataLen != 1)
			break;
		properties.movementAmplitude = rxMsg[6];
		return true;
	case 0x04:				// distance
		if (rxDataLen != 2)
			break;
		properties.distance = getShort(6);
		return true;
	case 0x05:				// orientation, x/y/z
		if (rxDataLen != 6)
			break;
		properties.x = getShort(6);
		properties.y = getShort(8);
		properties.z = getShort(10);
		return true;
	default:
		break;
	}
	MR60BHA1_LOGERROR("bad 0x80 messsage");
	return false;
}

// control = 0x81
bool MR60BHA1mmWave::breathingReport()
{
	switch (rxMsg[3]) {		// command
	case 0x00:				// startup report, breating monitoring state
		return false;
	case 0x01:				// breathing, normal high low none
		if (rxDataLen != 1)
			break;
		properties.breathingState = rxMsg[6];
		return true;
	case 0x02:				// breathing rate, 0..25
		if (rxDataLen != 1)
			break;
		properties.breathingRate = rxMsg[6];
		return true;
	case 0x05:				// breathing waveform
		if (rxDataLen != 5)
			break;
		memcpy(properties.breathingWaveform, rxMsg + 6, 5);
		return true;
	case 0x0B:				// slow breathing threshold report, 10..20
		return false;
	default:
		break;
	}
	MR60BHA1_LOGERROR("bad 0x81 messsage");
	return false;
}

// control = 0x84
bool MR60BHA1mmWave::sleepReport()
{
	switch (rxMsg[3]) {		// command
	case 0x00:				// startup report, sleep monitoring state
		return false;
	case 0x01:				// bed state
		if (rxDataLen != 1)
			break;
		properties.bedState = rxMsg[6];
		return true;
	case 0x02:				// sleep state, 0=deep, 1=light, 2=awake, 3=none
		if (rxDataLen != 1)
			break;
		properties.sleepState = rxMsg[6];
		return true;
	case 0x03:				// awake time, 0..65535 minutes
		if (rxDataLen != 2)
			break;
		properties.awakeTime = getShort(6);
		return true;
	case 0x04:				// light sleep time, 0..65535 minutes
		if (rxDataLen != 2)
			break;
		properties.lightSleepTime = getShort(6);
		return true;
	case 0x05:				// deep sleep time, 0..65535 minutes
		if (rxDataLen != 2)
			break;
		properties.deepSleepTime = getShort(6);
		return true;
	case 0x06:				// sleep quality score, 0..100, reported at end of sleep process
		if (rxDataLen != 1)
			break;
		properties.sleepScore = rxMsg[6];
		return true;
	case 0x0C:				// sleep status report
		if (rxDataLen != 8)
			break;
		// structure bytes match the message data
		MR60BHA1_ASSERT(sizeof(SleepStatusReport) == 8);
		memcpy(&properties.sleepStatusReport, rxMsg + 6, sizeof(SleepStatusReport));
		return true;
	case 0x0D:				// sleep quality analysis report (sleep summary)
		if (rxDataLen != 12)
			break;
		// structure bytes match the message data
		MR60BHA1_ASSERT(sizeof(SleepStatisticsReport) == 12);
		memcpy(&properties.sleepStatisticsReport, rxMsg + 6, sizeof(SleepStatisticsReport));
		// multibyte values are MS byte first
		properties.sleepStatisticsReport.minutesOfSleep = getShort(7);
		return true;
	case 0x0E:				// abnormal sleep report, 0=<4hrs, 1=>12hrs, 2=nobody slept, 3=none 
		if (rxDataLen != 1)
			break;
		properties.abnormalSleepPeriod = rxMsg[6];
		return true;
	case 0x0F:				// sleep reporting mode
		return false;
	case 0x10:				// sleep quality rating report, 0=none, 1=high quality, 2=medium, 3=poor
		if (rxDataLen != 1)	// output when sleep status ends
			break;
		properties.sleepQuality = rxMsg[6];
		return true;
	case 0x11:				// "abnormal struggling status report"
		if (rxDataLen != 1)	// 0=none, 1=normal, 2=abnormal struggling?
			break;
		properties.abnormalSleepMovementState = rxMsg[6];
		return true;
	case 0x12:				// unoccupied timing status report
		if (rxDataLen != 1)	// 0=none, 1=normal, 2=abnormal
			break;
		properties.nobodySleepingState = rxMsg[6];
		return true;
	// startup reports
	case 0x13:				// struggle switch
	case 0x14:				// no person switch
	case 0x15:				// no person delay minutes
	case 0x16:				// cutoff minutes
	case 0x1A:				// struggle sensitivity
		return false;
	default:
		break;
	}
	MR60BHA1_LOGERROR("bad 0x84 messsage");
	return false;
}

// control = 0x85
bool MR60BHA1mmWave::heartbeatReport()
{
	switch (rxMsg[3]) {		// command
	case 0x00:				// startup report, heartbeat monitoring enabled
		return false;
	case 0x02:				// heart rate, 60..120?
		if (rxDataLen != 1)
			break;
		properties.heartRate = rxMsg[6];
		return true;
	case 0x05:				// heart rate waveform, 5 bytes
		if (rxDataLen != 5)
			break;
		memcpy(properties.heartRateWaveform, rxMsg + 6, 5);
		return true;
	default:
		break;
	}
	MR60BHA1_LOGERROR("bad 0x85 messsage");
	return false;
}

// Send a message and use the state machine to receive the response the 
// state machine skips any report messages that may have been sent.
// The response is returned in 'rxMsg' and the response data length in 'rxDataLen'
//
// | 0    | 1    | 2       | 3       | 4    | 5   | 6       | 6+len | 7+len | 8+len |
// | 0x53 | 0x59 | control | command | 0x00 | len | data... | csum  | 0x54  | 0x43  |
// 
bool MR60BHA1mmWave::sendMessageAndGetResponse(byte control, byte command,
	const byte* data, uint datalen)
{
	byte msgStart[6] = { 0x53, 0x59, 0x00, 0x00, 0x00, 0x00 };
	byte msgEnd[3] = { 0x00, 0x54, 0x43 };
	msgStart[2] = control;
	msgStart[3] = command;
	msgStart[5] = datalen;
	msgEnd[0] = (byte)(checksumMsg(msgStart, 6) + checksumMsg(data, datalen));

	#ifdef DEBUG
	// show the message in hex
	byte buf[64];
	uint msglen = 6 + datalen + 3;
	MR60BHA1_ASSERT(msglen <= sizeof(buf));	// (just in case)
	memcpy(buf, msgStart, 6);
	memcpy(buf + 6, data, datalen);
	memcpy(buf + 6 + datalen, msgEnd, 3);
	MR60BHA1_LOGMSG(true, buf, msglen);
	#endif

	// clear receive buffer
	while (stream->available())
		stream->read();

	// write the message
	stream->write(msgStart, 6);
	stream->write(data, datalen);
	stream->write(msgEnd, 3);

	// get response, with timeout
	ulong tstart = millis();
	rxState = 0;
	while (!receiveNextMessage(msgStart)) {
		if ((millis() - tstart) > 1000) {
			// no error for 'init complete' polling which may have no response
			if (control != 0x05 && command != 0x81)
				MR60BHA1_LOGERROR("response timeout");
			return false;
		}
	}
	return true;
}

// Receive next message into rxMsg[]
// Use this for both report messages and command responses.
// cmdMsg = Command message if expecting a command response, or null 
// for a report message poll
// The control and command bytes are used check to ensure this is the 
// response to the command that was sent.
// For command responses, the timeout must be implemented by the caller.
// On return:
//   rxMsgLen  = full message length
//   rxDataLen = number of data bytes
// Returns true if a message has been received, false if not.
// This may need to be called more than once to receive a full message.
bool MR60BHA1mmWave::receiveNextMessage(const byte* cmdMsg /*=NULL*/)
{
	while (stream->available()) {
		byte b = stream->read();
		//MR60BHA1_SERIAL.printf(">%02X", b);

		// buffer all received characters
		if (rxState != 0) {
			if (rxIndex == sizeof(rxMsg)) {
				MR60BHA1_LOGERROR("rxMsg overflow");
				rxState = 0;
				return false;
			}
			rxMsg[rxIndex++] = b;
		}
		switch (rxState) {
		case 0:
			// start frame 1st byte
			if (b == 0x53) {
				rxMsg[0] = b;
				rxMsgLen = 0;
				rxDataLen = 0;
				rxLen = 0;
				rxIndex = 1;
				rxState = 1;
				break;
			}
			// character not part of message, ignore it
			break;
		case 1:
			// start frame 2nd byte
			rxState = b == 0x59 ? 2 : 0;
			break;
		case 2:
			// control byte | command byte | length word
			if (cmdMsg != NULL) {
				// if receiving a command response, 
				// validate the control and command bytes
				// restart receive if they don't match
				if (rxIndex == 3) {
					// control byte
					if (b != cmdMsg[2])
						rxState = 0;
					break;
				}
				if (rxIndex == 4) {
					// command byte
					if (b != cmdMsg[3])
						rxState = 0;
					break;
				}
			}
			if (rxIndex == 6) {
				// 2nd LS byte of length word (MS byte always 0)
				rxLen = (rxMsg[4] << 8) + rxMsg[5];
				if (rxLen == 0 || rxLen > 100) {
					MR60BHA1_LOGERROR("invalid rxLen");
					rxState = 0;
					break;
				}
				rxDataLen = rxLen;
				++rxLen;		// +1 byte for the checksum
				rxState = 3;
			}
			break;
		case 3:
			// receiving data, 'len' bytes
			// note that the data may contain end-of-frame bytes
			// that's why you need a state machine
			if (--rxLen == 0)
				rxState = 4;
			break;
		case 4:
			// end frame 1st byte
			rxState = b == 0x54 ? 5 : 0;
			break;
		case 5:
			// end frame 2nd byte
			rxState = 0;
			if (b != 0x43)
				break;
			// full message received
			rxMsgLen = rxIndex;
			MR60BHA1_LOGMSG(false, rxMsg, rxMsgLen);
			// verify the checksum
			if (checksumMsg(rxMsg, rxMsgLen - 3) != rxMsg[rxMsgLen - 3]) {
				MR60BHA1_LOGERROR("bad csum");
				return false;
			}
			lastResponseTime = millis();
			return true;
		default:
			MR60BHA1_LOGERROR("rx bug");
			rxState = 0;
			break;
		}
	}

	// full message not yet received
	return false;
}

// Returns the sum of a message, or part of a message
// the LS byte of the sum of all bytes before the checksum byte
byte MR60BHA1mmWave::checksumMsg(const byte* msg, uint msglen)
{
	byte cs = 0;
	for (int i = 0; i < msglen; ++i)
		cs += *msg++;
	return cs;
}

// Send a command to read one or more bytes
bool MR60BHA1mmWave::readBytes(byte control, byte command, byte* data, byte datalen)
{
	memset(data, 0, datalen);	// return 0s if it fails
	const byte b = 0x0F;		// message data is always 0x0F
	if (!sendMessageAndGetResponse(control, command, &b, 1))
		return false;
	if (rxDataLen != datalen) {
		MR60BHA1_LOGERROR("bad response length");
		return false;
	}
	memcpy(data, rxMsg + 6, datalen);
	return true;
}

// Read a 16-bit value, 'ushort' is always 16 bits
bool MR60BHA1mmWave::readShort(byte control, byte command, ushort* value)
{
	byte b[2];
	if (!readBytes(control, command, b, 2)) {
		*value = 0;
		return false;
	}
	// MS byte first
	*value = (rxMsg[6] << 8) + rxMsg[7];
	return true;
}

inline bool MR60BHA1mmWave::readByte(byte control, byte command, byte* value)
{
	return readBytes(control, command, value, 1);
}

inline bool MR60BHA1mmWave::writeByte(byte control, byte command, byte value)
{
	return sendMessageAndGetResponse(control, command, &value, 1);
}

