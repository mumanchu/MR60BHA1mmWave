///////////////////////////////////////////////////////////////////////////////
// Example for MicRadar R60ABD1 and Seeed Studio MR60BHA1 Arduino Library for
// 60GHz mmWave Sensor for Presence, Breathing, Heartbeat, Sleep Monitoring
// Developed using Visual Studio 2026 with the Visual Micro Extension
// Copyright (C) https://muman.ch + https://github.com/mumanchu, 2026.12.11
// If you re-use this software please include the above copyright notice
//
// For details see the github supository
// https://github.com/mumanchu/MR60BHA1mmWave

// Comment this out to hide the debug output
#define DEBUG

/**/
// Serial port used for MR60BHA1mmWave debug output (derived from Stream)
// the data sent to this port should be displayed on the Serial Monitor
#define MR60BHA1_SERIAL Serial

// The mmWave sensor object
#include "MR60BHA1mmWave.h"
MR60BHA1mmWave sensor;


// 'Serial1' is used for the mmWave sensor's UART, but the pins may be 
// different on each microcontroller board. Here are some examples...

#if defined(ARDUINO_SAM_DUE)
// The Arduino Due has Serial1 on TX1 (18) and RX1 (19), connect these to RX 
// and TX of the sensor
// !!!NOTE!!!  
// If you select "No Optimisation" for the Arduino Due, then the build may
// fail with this message:
//  "HardwareSerial.h:26: undefined reference to vtable for HardwareSerial"
// It's a problem with the board package code. Set it to "Default Optimisation",
// do a 'Clean solution' and re-build. Or use the fix described here:
// https://learn.adafruit.com/proper-step-debugging-atsamd21-arduino-zero-m0/paths-and-optimizations#fixing-some-core-files-2469468-17
#endif

#if defined(ARDUINO_ARCH_STM32)
// On the STM32F103 Nucleo board, 'Serial' is the USB port
// so we use USART1, TX=D8 (PA9), RX=D2 (PA10) for the mmWave sensor
//HardwareSerial Serial1(USART1);
Uart Serial1(USART1);
#endif

#if defined(ARDUINO_ARCH_AVR)
// SoftwareSerial will not work at 115200 baud on AVR processors
//TODO
#endif

#if defined(ARDUINO_SAMD_ZERO)
// Arduino Zero has 'Serial1' on pin 0 (RX) and pin 1 (TX), so you don't need 
// to do anything. 'Serial' is the USB port, so connect your Serial Monitor to 
// the port called 'Atmel Corp. EDBG CMSIS-DAP'
#endif

#if defined(ARDUINO_ARCH_ESP32)
// For the ESP32s, Serial1's pins can be defined
// see the code in setup() below
#endif


// Get ready...
void setup()
{
	// Use different pins for Serial logging on the STM32 Nucleo-64 boards,
	// else Serial is the USB port which is also used for download
	#ifdef ARDUINO_NUCLEO_64
	MR60BHA1_SERIAL.setTx(PC_10);
	MR60BHA1_SERIAL.setRx(PC_11);
	#endif

	// 'Serial' is the port for the Serial Monitor
	MR60BHA1_SERIAL.begin(115200);
	delay(1000);

	// PuTTY clear screen and scrollback
	// comment this out if you're not using PuTTY
	MR60BHA1_SERIAL.print("\033[2J\033[H\033[3J");

	MR60BHA1_SERIAL.println("MR60BHA1mmWave Started...\r\n");
	MR60BHA1_SERIAL.flush();

	// 'Serial1' is the port for the mmWave sensor
	Serial1.begin(115200);

	#if defined(ARDUINO_ARCH_ESP32)
	// for the ESP32s, Serial1's pins can be defined
	Serial1.setPins(6 /*rxPin*/, 7 /*txPin*/);
	#endif

	// Initialise the mmWave sensor
	// this waits up to 5 seconds from power-up until the sensor is ready
	if (!sensor.begin(&Serial1)) {
		MR60BHA1_SERIAL.println("sensor.begin() failed");
		MR60BHA1_SERIAL.flush();
		while (1) yield();
	}

	// display some data
	displayProductInformation();
	displayConfiguration();

	#if 0
	// do one-time configuration
	// settings are stored in nonvolatile memory, 
	// so you only need to program them once!
	MR60BHA1mmWave::Configuration wrcfg = { };
	wrcfg.presenceMonitoringEnabled = true;
	wrcfg.heartbeatMonitoringEnabled = true;
	wrcfg.breathingMonitoringEnabled = true;
	wrcfg.sleepMonitoringEnabled = true;
	wrcfg.sleepReportingMode = 0;
	wrcfg.endOfSleepDelay = 10;
	wrcfg.slowBreathingThreshold = 10;
	wrcfg.abnormalSleepMovementMonitoringEnabled = true;
	wrcfg.abnormalSleepMovementSensitivity = 1;
	wrcfg.nobodySleepingMonitoringEnabled = true;
	wrcfg.nobodySleepingDelay = 30;
	bool ok = sensor.writeConfiguration(wrcfg);
	#endif
}

// Go!
void loop()
{
	ulong t = millis();

	// poll the mmWave sensor for messages
	// must be polled at least every 500mS else report messages may be missed
	if (sensor.receiveNextMessage()) {
		// if a new report message has arrived, process it and update the
		// sensor.properties data (this is a separate method because you may 
		// want to override it)
		uint messageId;
		if (sensor.processReportMessage(&messageId)) {
			// valid message received, do optional application-specific processing
			customMessageProcessing(messageId);
		}
	}
	else {
		// in critical applications, use the lastResponseTime for 
		// online/offline detection
		static bool offline = false;
		if ((t - sensor.lastResponseTime) > 65000) {
			// no messages for x seconds, sensor is off line
			if (!offline) {
				offline = true;
				MR60BHA1_SERIAL.println("*** Sensor offline ***");
				MR60BHA1_SERIAL.flush();
			}
		}
		else if (offline) {
			// sensor is back on line
			MR60BHA1_SERIAL.println("*** Sensor back online ***");
			MR60BHA1_SERIAL.flush();
			offline = false;
		}
	}
}

// Do application-specific message processing, such as detecting changes,
// handling emergencies, saving end-of-sleep summaries, etc.
// (or use a derived class as shown in README.md)
// The messageId is a combination of the 'control' and the 'command' 
// bytes, '(control << 8) + command'. These values can be found from the
// processReportMessage() code. 
// Tip: You could #define these, if you like typing. But they are only 
// used in one place and they will never change, so (to me) it makes 
// no sense to #define them, it's just 'obfuscation'.
void customMessageProcessing(uint messageId)
{
	switch (messageId) {
	case 0x8001:		// occupiedState
		MR60BHA1_SERIAL.println("<occupied state report>");
		static byte oldOccupiedState = 0xff;
		if (sensor.properties.occupiedState != oldOccupiedState) {
			oldOccupiedState = sensor.properties.occupiedState;
			//TODO occupied state changed
		}
		break;
	case 0x8401:		// bedState
		MR60BHA1_SERIAL.println("<bed state report>");
		break;
	case 0x8402:		// sleepState
		MR60BHA1_SERIAL.println("<sleep state report>");
		break;
	case 0x840C:		// sleepStatusReport
		MR60BHA1_SERIAL.println("<sleep status report>");
		break;
	case 0x840D:		// sleepStatisticsReport
		MR60BHA1_SERIAL.println("<sleep statistics report>");
		break;
	}
	MR60BHA1_SERIAL.flush();
}

// Read and display the sensor's product information
bool displayProductInformation()
{
	char productModel[16], productId[16], hardwareModel[16], firmwareVersion[16];
	byte protocolVersion;
	if (!sensor.getProductInformation(productModel, productId, hardwareModel,
		firmwareVersion, &protocolVersion)) {
		MR60BHA1_LOGERROR("getProductInformation() failed");
		return false;
	}
	MR60BHA1_SERIAL.println();
	MR60BHA1_SERIAL.println("PRODUCT INFORMATION");
	MR60BHA1_SERIAL.print("ProductModel = ");
	MR60BHA1_SERIAL.println(productModel);
	MR60BHA1_SERIAL.print("ProductId =s");
	MR60BHA1_SERIAL.println(productId);
	MR60BHA1_SERIAL.print("HardwareModel = ");
	MR60BHA1_SERIAL.println(hardwareModel);
	MR60BHA1_SERIAL.print("FirmwareVersion = ");
	MR60BHA1_SERIAL.println(firmwareVersion);
	MR60BHA1_SERIAL.print("ProtocolVersion = ");
	MR60BHA1_SERIAL.println(protocolVersion);
	MR60BHA1_SERIAL.println();
	MR60BHA1_SERIAL.flush();
	return true;
}

// Read and display the sensor's configuration
bool displayConfiguration()
{
	MR60BHA1mmWave::Configuration cfg;
	if (!sensor.getConfiguration(&cfg)) {
		MR60BHA1_LOGERROR("getConfiguration() failed");
		return false;
	}
	MR60BHA1_SERIAL.println();
	MR60BHA1_SERIAL.println("CONFIGURATION");
	MR60BHA1_SERIAL.print("presenceMonitoringEnabled = ");
	MR60BHA1_SERIAL.println(cfg.presenceMonitoringEnabled);
	MR60BHA1_SERIAL.print("heartbeatMonitoringEnabled = ");
	MR60BHA1_SERIAL.println(cfg.heartbeatMonitoringEnabled);
	MR60BHA1_SERIAL.print("breathingMonitoringEnabled = ");
	MR60BHA1_SERIAL.println(cfg.breathingMonitoringEnabled);
	MR60BHA1_SERIAL.print("sleepMonitoringEnabled = ");
	MR60BHA1_SERIAL.println(cfg.sleepMonitoringEnabled);
	MR60BHA1_SERIAL.print("sleepReportingMode = ");
	MR60BHA1_SERIAL.println(cfg.sleepReportingMode);
	MR60BHA1_SERIAL.print("endOfSleepDelay = ");
	MR60BHA1_SERIAL.println(cfg.endOfSleepDelay);
	MR60BHA1_SERIAL.print("slowBreathingThreshold = ");
	MR60BHA1_SERIAL.println(cfg.slowBreathingThreshold);
	MR60BHA1_SERIAL.print("abnormalSleepMovementMonitoringEnabled = ");
	MR60BHA1_SERIAL.println(cfg.abnormalSleepMovementMonitoringEnabled);
	MR60BHA1_SERIAL.print("abnormalSleepMovementSensitivity = ");
	MR60BHA1_SERIAL.println(cfg.abnormalSleepMovementSensitivity);
	MR60BHA1_SERIAL.print("nobodySleepingMonitoringEnabled = ");
	MR60BHA1_SERIAL.println(cfg.nobodySleepingMonitoringEnabled);
	MR60BHA1_SERIAL.print("nobodySleepingDelay = ");
	MR60BHA1_SERIAL.println(cfg.nobodySleepingDelay);
	MR60BHA1_SERIAL.println();
	MR60BHA1_SERIAL.flush();
	return true;
}


