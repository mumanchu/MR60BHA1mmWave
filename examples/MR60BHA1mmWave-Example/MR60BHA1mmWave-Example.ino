///////////////////////////////////////////////////////////////////////////////
// Example for MicRadar R60ABD1 and Seeed Studio MR60BHA1 Arduino Library for
// 60GHz mmWave Sensor for Presence, Breathing, Heartbeat, Sleep Monitoring
// Developed using Visual Studio 2026 with the Visual Micro Extension
// Copyright (C) https://muman.ch + https://github.com/mumanchu, 2026.12.12
// If you re-use this software please include the above copyright notice
//
// For details see the github supository
// https://github.com/mumanchu/MR60BHA1mmWave

// Comment this out to hide the debug output
#define DEBUG

/**/
// Serial port used for MR60BHA1mmWave debug output (derived from Stream)
// the data sent to this port should be displayed on the Serial Monitor
#define SERIAL_MONITOR Serial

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
	SERIAL_MONITOR.setTx(PC_10);
	SERIAL_MONITOR.setRx(PC_11);
	#endif

	// 'Serial' is the port for the Serial Monitor
	SERIAL_MONITOR.begin(115200);
	delay(1000);

	// PuTTY clear screen and scrollback
	// comment this out if you're not using PuTTY
	SERIAL_MONITOR.print("\033[2J\033[H\033[3J");

	SERIAL_MONITOR.println("MR60BHA1mmWave Started...\r\n");
	SERIAL_MONITOR.flush();

	// 'Serial1' is the port for the mmWave sensor
	Serial1.begin(115200);

	#if defined(ARDUINO_ARCH_ESP32)
	// for the ESP32s, Serial1's pins can be defined
	Serial1.setPins(6 /*rxPin*/, 7 /*txPin*/);
	#endif

	// Initialise the mmWave sensor
	// this waits up to 5 seconds from power-up until the sensor is ready
	if (!sensor.begin(&Serial1)) {
		SERIAL_MONITOR.println("sensor.begin() failed");
		SERIAL_MONITOR.flush();
		while (1) 
			yield();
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
	wrcfg.agitatedSleepMonitoringEnabled = true;
	wrcfg.agitatedSleepSensitivity = 1;
	wrcfg.nobodySleepingMonitoringEnabled = true;
	wrcfg.nobodySleepingDelay = 30;
	if (!sensor.setConfiguration(wrcfg)) {
		// note: could be caused by an invalid parameter
		SERIAL_MONITOR.println("sensor.writeConfiguration() failed");
		SERIAL_MONITOR.flush();
	}
	#endif
}

// Go!
void loop()
{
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
		if ((millis() - sensor.lastResponseTime) > 65000) {
			// no messages for x seconds, sensor is off line
			if (!offline) {
				offline = true;
				SERIAL_MONITOR.println("*** Sensor offline ***");
				SERIAL_MONITOR.flush();
			}
		}
		else if (offline) {
			// sensor is back on line
			SERIAL_MONITOR.println("*** Sensor back online ***");
			SERIAL_MONITOR.flush();
			offline = false;
		}
	}
}

// Do application-specific message processing, such as detecting changes,
// handling emergencies, saving end-of-sleep summaries, etc.
// (or use a derived class as shown in README.md)
// The messageId is a combination of the message's 'control' and 'command' 
// bytes, '(control << 8) + command'. These values can be found from the
// processReportMessage() code. 
// Tip: You could #define these, if you like typing. But they are only 
// used in one place and they will never change, so (to me) it makes no
// sense to #define them, it's just obfuscation.
void customMessageProcessing(uint messageId)
{
	switch (messageId) {
	case 0x8001:		// occupiedState
		SERIAL_MONITOR.println("<occupied state report>");
		static byte oldOccupiedState = 0xff;
		if (sensor.properties.occupiedState != oldOccupiedState) {
			oldOccupiedState = sensor.properties.occupiedState;
			//TODO occupied state changed
		}
		break;
	case 0x8401:		// bedState
		SERIAL_MONITOR.println("<bed state report>");
		break;
	case 0x8402:		// sleepState
		SERIAL_MONITOR.println("<sleep state report>");
		break;
	case 0x840C:		// sleepStatusReport
		SERIAL_MONITOR.println("<sleep status report>");
		break;
	case 0x840D:		// sleepStatisticsReport
		SERIAL_MONITOR.println("<sleep statistics report>");
		break;
	case 0x8411:		// agitatedSleepState
		SERIAL_MONITOR.println("<agitated sleep state report>");
		break;
	}
	SERIAL_MONITOR.flush();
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
	SERIAL_MONITOR.println();
	SERIAL_MONITOR.println("PRODUCT INFORMATION");
	SERIAL_MONITOR.print("ProductModel = ");
	SERIAL_MONITOR.println(productModel);
	SERIAL_MONITOR.print("ProductId = ");
	SERIAL_MONITOR.println(productId);
	SERIAL_MONITOR.print("HardwareModel = ");
	SERIAL_MONITOR.println(hardwareModel);
	SERIAL_MONITOR.print("FirmwareVersion = ");
	SERIAL_MONITOR.println(firmwareVersion);
	SERIAL_MONITOR.print("ProtocolVersion = ");
	SERIAL_MONITOR.println(protocolVersion);
	SERIAL_MONITOR.println();
	SERIAL_MONITOR.flush();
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
	SERIAL_MONITOR.println();
	SERIAL_MONITOR.println("CONFIGURATION");
	SERIAL_MONITOR.print("presenceMonitoringEnabled = ");
	SERIAL_MONITOR.println(cfg.presenceMonitoringEnabled);
	SERIAL_MONITOR.print("heartbeatMonitoringEnabled = ");
	SERIAL_MONITOR.println(cfg.heartbeatMonitoringEnabled);
	SERIAL_MONITOR.print("breathingMonitoringEnabled = ");
	SERIAL_MONITOR.println(cfg.breathingMonitoringEnabled);
	SERIAL_MONITOR.print("sleepMonitoringEnabled = ");
	SERIAL_MONITOR.println(cfg.sleepMonitoringEnabled);
	SERIAL_MONITOR.print("sleepReportingMode = ");
	SERIAL_MONITOR.println(cfg.sleepReportingMode);
	SERIAL_MONITOR.print("endOfSleepDelay = ");
	SERIAL_MONITOR.println(cfg.endOfSleepDelay);
	SERIAL_MONITOR.print("slowBreathingThreshold = ");
	SERIAL_MONITOR.println(cfg.slowBreathingThreshold);
	SERIAL_MONITOR.print("agitatedSleepMonitoringEnabled = ");
	SERIAL_MONITOR.println(cfg.agitatedSleepMonitoringEnabled);
	SERIAL_MONITOR.print("agitatedSleepSensitivity = ");
	SERIAL_MONITOR.println(cfg.agitatedSleepSensitivity);
	SERIAL_MONITOR.print("nobodySleepingMonitoringEnabled = ");
	SERIAL_MONITOR.println(cfg.nobodySleepingMonitoringEnabled);
	SERIAL_MONITOR.print("nobodySleepingDelay = ");
	SERIAL_MONITOR.println(cfg.nobodySleepingDelay);
	SERIAL_MONITOR.println();
	SERIAL_MONITOR.flush();
	return true;
}

