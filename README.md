# Arduino Library for MicRadar R60ABD1 and Seeed Studio MR60BHA1 60GHz mmWave Sensors

_** PRELIMINARY ** Subject to change without notice_

<br/>


This `MR60HBA1mmWave` C++ class works (or will eventualy work ;-) for the Seeed Studio MR60BHA1 and the MicRadar R60ABD1 60GHz mmWave sensors. These are designed for presence, breathing, heart rate and sleep monitoring.

The MicRadar R60ABD1 and the Seeed Studio MR60BHA1 are the same board, but have slightly different versions of the firmware, see next section.

<img height="300" alt="MR60BHA1 and R60ABD1 mmWave sensors" src="images/mr60bha1-r60abd1.jpg" />

60GHz mmWave sensors are superceding the old 24GHz models. 

60GHz sensors use a shorter wavelength (~5mm) and have a wider bandwidth for higher precision and improved micro-motion sensing. This makes them more suitable for breathing and heart rate monitoring. They have much smaller antennas, so the boards are smaller too.

24GHz sensors use a longer wavelength (~12.5mm), which gives them a longer range. They are cheaper and have better obstacle penetration, but are not so good at sensing micro-motions like breathing and heart rates.

Some companies have already made their 24GHz models obsolete. I don't know why, because the 24GHz models are fine for low-cost presence and motion detection. They are _way better_ than the old PIR detectors, which are still on sale and often cost much more! Several of the _mumanchu_ libraries are for these now obsolete 24GHz sensors :-(  But don't worry, you can still buy them on AliExpress for less than 2 bucks each!

The 60GHz boards only have a detection range of 0.4 to 2 metres. 24GHz verions can have a range of up to 8 metres or more!

These sensors need VCC 5V at 150mA, but the GPIOs are 3.3V, so the boards can be used safely with 3.3V microcontrollers. But if you are using a 5V microcontroller, it would be a good idea to put a 10K resistor between the MCU's TX and the sensor's RX pin just in case the sensor's RX input is not 5V tolerant. There is nothing in the documentation about this.


_TODO is micradar and seed studio fw the same? i only have a MicRadar board à ce moment_ \
_TODO list tested fw versions_ \
_TODO what's best way to update firmware without using a hideously expensive j-link box?_


## Firmware Versions and Firmware Updates

I have a MicRadar R60ABD1 board which reports,
```
ProductModel = R60ASM1
ProductId = 0.0.1
HardwareModel = R60A
FirmwareVersion = G60SM1SYv010310
ProtocolVersion = 1
```

The Seeed Studio Wiki describes how to update the MR60BHA1 board's firmware. It proposes two firmware update files, `Jlink_MR60BHA1-V230104.bin` and `Jlink_MR60BHA1-V230904.bin`. Both are over three years old.

The first file contains firmware version `G60SM1SYv010009` (v1.0.9). The second more recent file contains `G60SM1SYv010108` (v1.1.8). I found the version numbers by examining the contents of the `.bin` files with a hex file editor.

Both of these versions are far older than the version in my MicRadar board, which is `G60SM1SYv010310` (v1.3.10). So, unfortunatly, I'm not going to "update" it.

More tests will be done when the Seeed Studio board arrives. My library must be tested with older firmware versions. 

Maybe I can upload the firmware from the MicRadar board and use it to update the Seeed Studio board...

_TODO Should I implement the OTA firmware update methods and provide a firmware update feature in the library?_


## Configuration

These sensors have very few configurable parameters. Most of the work is already done by the firmware. 

The configurable parameters are stored in nonvolatile memory, so they only need to be programmed once. There is no need to configure them in `setup()` every time the program starts.

You can only configure what is monitored (enabled/disabled): 

* Presence monitoring
* Breathing monitoring + slow breathing threshold
* Heartrate monitoring
* Sleep monitoring
* Agitated sleep monitoring + sensitivity
* Nobody sleeping monitoring + timeout

The library has a single method called `setConfiguration()` which will program all the configurable parameters in one go, from a pre-initialized `Configuration` stucture. This is illustrated in the example sketch. You only need to call this once, then you can patch it out. The chip restores the settings from nonvolatile memory on every power-up. Naturally, there's a `getConfiguration()` method too.

What is monitored is configured with the `xxxMontoringEnabled` values. I'm not sure what effect disabling the monitoring has, apart from reducing the number of report messages. Par exemple, does it affect the emitted radar signals? Or just the processing of the radar reflections? Does disabling monitoring improve or diminish the sensitivity or accuracy of the remaining features? ...

The _sleep reporting mode_ can also be configured with the `setSleepReportingMode()` method. This can be _real-time sleep reporting mode_, where `SleepStatusReport` data is sent every 10 minutes. Or _sleep state transmission mode_, where the `SleepStatisticsReport` data is sent only when the _sleep process_ is over. (But the manual does not define precisely how the _sleep process_ is monitored, or how it ends.)


## Polling and 'Report Data Changed' Events

The sensor's report messages should be polled from `loop()` by calling `receiveNextMessage()`, at least every 500 milliseconds to avoid losing report messages. This receives and validates the next message, storing the complete message in `rxMsg`, from where it can be processed.

To process the message, call `processReportMessage()`. This updates the sensor's `properties` structure with the new data from the report message. `processReportMessage()` returns the `messageId`, which can be used for additional message processing and change detection, as described below.

`processReportMessage()` is a separate method because you may want to override it in a derived class if you need different behaviour.

```cpp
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
```

Special actions may need to be taken if something changes, such as unoccupied -> occupied, in-bed -> out-of-bed, breathing -> not breathing, or a new sleep status report has arrived, etc. Because so much data is reported by the sensor, and we don't know which data is important to the application, it doesn't make sense to implement any of this in the library.

There are three ways to handle "report data changed" events:

* Implement special message handling using the `messageId`, as shown in the example sketch.
* Create a derived class and override the report message handling methods, see below.
* Modify the source code directly. This is probably what I would do, but then you won't be able to take advantage of library updates and bug fixes by installing the latest version of the library.

### Using the `messageId`

Special handling can be implemented using the hex `messageId` to determine the report message that has just been processed. The messageId is a combination of the `control` and the `command` bytes, `(control << 8) + command`. The messageId values can be found from the message definitions in the user manual, or by examining the `switch()` statements in the library's report processing methods. Using the manual may be difficult, because the message names are translations from the original Chinese and are not always consistent. 

The example sketch shows how to do this.

These are the message id categories, identified by the `control` byte. `cc` is the command byte which identifies the property.

```
0x80cc = Presence report
0x81cc = Breathing report
0x84cc = Sleeping report
0x85cc = Heartbeat report
```

### Overriding the report processing methods in a derived class

This is probably the best way to do it, but it's a bit more complicated.

You can copy/paste and edit the `switch` statements from the original methods in `MR60BHA1mmWave.h`.

```cpp
// Example of derived class for custom report message processing

#include "MR60BHA1mmWave.h"

class MyMR60BHA1mmWave : public MR60BHA1mmWave
{
protected:
    // Override these methods
    bool presenceReport();
    bool heartbeatReport();
    bool breathingReport();
    //bool sleepReport();   // keep the base class version
};

bool MyMR60BHA1mmWave::presenceReport()
{
    //TODO add custom report message handling here
    switch (rxMsg[3]) {     // command
    case 0x01:              // existance, occupied/unoccupied
        properties.occupiedState = rxMsg[6] == 0;
        return true;
    }
    // let the base class handle the rest
    return MR60BHA1mmWave::presenceReport();
}

bool MyMR60BHA1mmWave::heartbeatReport()
{
    //TODO add custom report message handling here
    return MR60BHA1mmWave::heartbeatReport();
}

bool MyMR60BHA1mmWave::breathingReport()
{
    //TODO add custom report message handling here
    return MR60BHA1mmWave::breathingReport();
}

// Keep the base class version
//bool MyMR60BHA1mmWave::sleepReport()
//{
//	return MR60BHA1mmWave::sleepReport();
//}

MyMR60BHA1mmWave sensor;
```


## Class Reference

This provides an overview of the class's features. For full details of the methods, see the comments in the [source code](./src/MR60BHA1mmWave.h).

As usual, the C++ code is all in a single include file (`.h`). The Arduino architecture means you don't need to `#include` all the C++ include files like `stdlib.h`, `string.h` etc. But you may have to include these if you are using the class in a different environment.

You might think that this library's symbol names are too long, i.e. `agitatedSleepMonitoringEnabled` (已启用睡眠躁动监测). This is undoubtedly true, but they are still difficult to understand. Abbreviations could be even worse, how about `asmEnabled` or `agSlpModEn`?

```cpp
class MR60BHA1mmWave
{
public:
    char firmwareVersion[16];   // use these if there are differences in the protocol
    byte protocolVersion;
    ulong lastResponseTime;     // time of last response message, including 'heartbeat'

    // Use 1-byte structure member packing to optimize memory use
    #pragma pack(push)
    #pragma pack(1)

    // All the configurable data, for getConfiguration() and setConfiguration()
    struct Configuration
    {
        byte presenceMonitoringEnabled;     // 1=enabled, 0=disabled
        byte heartbeatMonitoringEnabled;    // 1=enabled, 0=disabled
        byte breathingMonitoringEnabled;    // 1=enabled, 0=disabled
        byte sleepMonitoringEnabled;        // 1=enabled, 0=disabled
        byte sleepReportingMode;            // 0=real-time, 1=at end of sleep state
        byte endOfSleepDelay;               // 5..120 minutes
        byte slowBreathingThreshold;        // 10..20
        byte agitatedSleepMonitoringEnabled;    // 1=enabled, 0=disabled
        byte agitatedSleepSensitivity;          // 0=low, 1=medium, 2=high
        byte nobodySleepingMonitoringEnabled;   // 1=enabled, 0=disabled
        byte nobodySleepingDelay;           // 30..180 minutes in steps of 10
    };

    // This data is reported every 10 minutes when in "real-time sleep status 
    // reporting mode", see 'setSleepReportingMode()'
    // note: struct byte layout is exactly the same as the report message data
    struct SleepStatusReport
    {
        byte occupiedState;         // 1=occupied, 0=unoccupied 
        byte sleepState;            // 0=deep sleep, 1=light sleep, 2=awake, 3=none (*)
        byte averageBreaths;        // average breaths per minute over 10 minutes
        byte averageHeartRate;      // average heartrate betper-per-minute over 10 mins
        byte numberOfTurns;         // 0..255, number of turn-overs in 10 minutes
        byte percentLargeMovements; // large movements over 10 minutes, 0..100%
        byte percentSmallMovements; // small movements over 10 minutes, 0..100%
        byte breathingPauses;       // sleep apnea count, no. of pauses over 10 mins
    };

    // This data is reported when the sensor detemines the "sleep period" is over
    // note: struct byte layout is exactly the same as the report message data
    struct SleepStatisticsReport
    {
        byte sleepScore;            // sleep quality score, 0..100
        ushort minutesOfSleep;      // 0..65535 (0..1092 hours!)
        byte percentAwake;          // 0..100%
        byte percentLightSleep;     // 0..100%
        byte percentDeepSleep;      // 0..100%
        byte minutesOutOfBed;       // during sleep process
        byte numberOfTimesOutOfBed; // max. 255, should be enough
        byte numberOfTurns;         // number of turn-overs
        byte averageBreaths;        // average breaths per minute
        byte averageHeartRate;      // average beats per minute
        byte breathingPauses;       // no. of breathing pauses, apnea count
    };

    // This structure holds all the sensor's data from the report messages
    // [xxx] indicates when it is reported, e.g. [1s], [10mins], [on change], ...
    struct MR60BHA1Properties
    {
        // Presence Monitoring
        byte outOfBoundsState;      // 1=out of bounds, 0=in range [on change]
        byte occupiedState;         // 1=occupied, 0=unoccupied [on change]
        byte movementState;         // 0=none, 1=stationary, 2=active [on change]
        byte movementAmplitude;     // 0..100 [1s]
        ushort distance;            // 0..65535 cm [2s]
        ushort x, y, z;             // three axis orientation [2s]

        // Heart Monitoring
        byte heartRate;             // beats-per-minute [3s]
        byte heartRateWaveform[5];  // (**) [1s]

        // Breathing Monitoring (respiration)
        byte breathingState;        // 1=normal, 2=fast, 3=slow, 4=none [on change]
        byte breathingRate;         // breaths-per-minute [3s]
        byte breathingWaveform[5];  // (**) [1s]

        // Sleep Monitoring
        byte bedState;              // 0=bed empty, 1=bed occupied, 2=none(*) [on change]
        byte sleepState;            // 0=deep sleep, 1=light sleep, 2=awake, 3=none(*) [10mins]
        ushort awakeTime;           // 0..65535 minutes (0..1092 hours) [10mins]
        ushort lightSleepTime;      // 0..65535 minutes [10mins]
        ushort deepSleepTime;       // 0..65535 minutes [10mins]
        byte sleepScore;            // 0..100 [end sleep]
        byte sleepQuality;          // 0=none, 1=high quality, 2=medium, 3=poor [end sleep]
        byte agitatedSleepState;    // 0=unknown, 1=normal, 2=abnormal (agitated) [on change]
        byte abnormalSleepState;    // 0=<4 hours, 1=>12 hours, 2=nobody slept, 3=none [end sleep]
        byte nobodySleepingState;   // 0=unknown, 1=normal, 2=abnormal (nobody sleeping) [on change]

        // Data from the two multi-value sleep report messages
        SleepStatusReport sleepStatusReport;            // [10mins]
        SleepStatisticsReport sleepStatisticsReport;    // [end sleep]
    };
    // Notes
    // (*) set to 'none' when real-time data transfer mode is ON
    // (**) 5 values over 1 second, 0..255 = -128..0..+127, center value 128 = 0

    #pragma pack(pop)   /* back to default structure member packing */

    // This structure holds all the data from the polled report messages
    MR60BHA1Properties properties;

    // Methods
    bool begin(Stream* stream);
    bool getProductInformation(char* productModel, char* productId,
        char* hardwareModel, char* firmwareVersion, byte* protocolVersion);
    bool reset();
    bool isAlive();

    // Configuration
    // note: the configuration are saved in nonvolatile memory, do not 
    // configure them every time in setup(), do it once, only if needed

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
    bool setAgitatedSleepMonitoringEnabled(byte enabled);
    bool getAgitatedSleepMonitoringEnabled(byte* enabled);
    bool setAgitatedSleepSensitivity(byte sensitivity);
    bool getAgitatedSleepSensitivity(byte* sensitivity);
    bool setNobodySleepingMonitoringEnabled(byte enabled);
    bool getNobodySleepingMonitoringEnabled(byte* enabled);
    bool setNobodySleepingDelay(byte nobodySleepingDelay);
    bool getNobodySleepingDelay(byte* nobodySleepingDelay);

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
    bool getAbnormalSleepState(byte* abnormalSleepState);
    bool getAgitatedSleepState(byte* agitatedSleepState);
    bool getNobodySleepingState(byte* nobodySleepingState);
    bool getSleepStatusReport(SleepStatusReport* report);
    bool getSleepStatisticsReport(SleepStatisticsReport* report);

    // Message processing
    virtual bool processReportMessage(uint* messageId);
    bool receiveNextMessage(const byte* cmdMsg = NULL);
};
```

## Example Sketch

The [example sketch](./examples/MR60BHA1mmWave-Example/MR60BHA1mmWave-Example.ino) displays the Product Information and the current Configuration. It also shows all the messages sent '>>>' and received '<<<' in hexadecimal.

The first time you run this, make a copy of the original configuration so you can restore it if necessary.

The code to change the configuration is commented out. To change the configuration, uncomment this code and modify the `MR60BHA1mmWave::Configuration wrcfg` values. Run the sketch once, then comment it out again because the new configuration will have been stored in novolatile memory and you won't need to configure it again. Unless you want to change it.

`Serial` is used for the serial monitor (debug) output. `Serial1` is used for connection to the sensor.

Each microcontroller has slightly different serial port handling, with different TX/RX pin numbers, so you may need to modify the code. The sketch has examples for several different types, which are selected by the `#if defined (...)` statements.

> [!NOTE]
> The behaviour will be different if the sensor was powered off and on. If you just download an updated program, then the sensor will not have had its power-up reset (or even any reset at all). It will already be initialised, configured and running.

Here's an example of the output after a power-up reset,
```
MR60BHA1mmWave Started...
                                     <- five second delay after power-up
>>> 53 59 01 80 00 01 0F 3D 54 43    <- the first inquiry always fails
Error: response timeout
>>> 53 59 01 80 00 01 0F 3D 54 43    <- retry
<<< 53 59 01 80 00 01 0F 3D 54 43    <- now we get a response
>>> 53 59 02 A4 00 01 0F 62 54 43    <- read product information
<<< 53 59 02 A4 00 10 47 36 30 53 4D 31 53 59 76 30 31 30 33 31 30 00 27 54 43
>>> 53 59 02 A5 00 01 0F 63 54 43
<<< 53 59 02 A5 00 01 01 55 54 43
>>> 53 59 02 A1 00 01 0F 5F 54 43
<<< 53 59 02 A1 00 08 52 36 30 41 53 4D 31 00 21 54 43
>>> 53 59 02 A2 00 01 0F 60 54 43
<<< 53 59 02 A2 00 08 30 2E 30 2E 31 00 00 00 45 54 43
>>> 53 59 02 A3 00 01 0F 61 54 43
<<< 53 59 02 A3 00 05 52 36 30 41 00 4F 54 43
>>> 53 59 02 A4 00 01 0F 62 54 43
<<< 53 59 02 A4 00 10 47 36 30 53 4D 31 53 59 76 30 31 30 33 31 30 00 27 54 43
>>> 53 59 02 A5 00 01 0F 63 54 43
<<< 53 59 02 A5 00 01 01 55 54 43

PRODUCT INFORMATION
ProductModel = R60ASM1
ProductId = 0.0.1
HardwareModel = R60A
FirmwareVersion = G60SM1SYv010310
ProtocolVersion = 1

>>> 53 59 80 80 00 01 0F BC 54 43    <- read configuration
<<< 53 59 80 80 00 01 01 AE 54 43
>>> 53 59 85 80 00 01 0F C1 54 43
<<< 53 59 85 80 00 01 01 B3 54 43
>>> 53 59 81 80 00 01 0F BD 54 43
<<< 53 59 81 80 00 01 01 AF 54 43
>>> 53 59 84 80 00 01 0F C0 54 43
<<< 53 59 84 80 00 01 01 B2 54 43
>>> 53 59 84 8C 00 01 0F CC 54 43
<<< 53 59 84 8C 00 01 00 BD 54 43
>>> 53 59 84 96 00 01 0F D6 54 43
<<< 53 59 84 96 00 01 0A D1 54 43
>>> 53 59 84 8B 00 01 0F CB 54 43
<<< 53 59 84 8B 00 01 0A C6 54 43
>>> 53 59 84 93 00 01 0F D3 54 43
<<< 53 59 84 93 00 01 01 C5 54 43
>>> 53 59 84 9A 00 01 0F DA 54 43
<<< 53 59 84 9A 00 01 01 CC 54 43
>>> 53 59 84 94 00 01 0F D4 54 43
<<< 53 59 84 94 00 01 01 C6 54 43
>>> 53 59 84 95 00 01 0F D5 54 43
<<< 53 59 84 95 00 01 1E E4 54 43

CONFIGURATION
presenceMonitoringEnabled = 1
heartbeatMonitoringEnabled = 1
breathingMonitoringEnabled = 1
sleepMonitoringEnabled = 1
sleepReportingMode = 0
endOfSleepDelay = 10
slowBreathingThreshold = 10
agitatedSleepMonitoringEnabled = 1
agitatedSleepSensitivity = 1
nobodySleepingMonitoringEnabled = 1
nobodySleepingDelay = 30

<<< 53 59 80 05 00 06 00 00 00 00 00 00 37 54 43    <- start of report messages
<<< 53 59 80 03 00 01 02 32 54 43
<<< 53 59 80 04 00 02 00 00 32 54 43
<<< 53 59 80 05 00 06 00 00 00 00 00 00 37 54 43
...
```

<br/>

There were some terms in the user manual which I found very difficult to understand. Here are my interpretations of what they mean...


## What is "Abnormal struggling" ?

This unusual term is used regularly in the manual. "Abnormal struggling" is a literal translation of the Chinese 异常挣扎状态.

It is a safety alert feature that detects intense, erratic or distress-related body movements while a person is in bed. 

This feature is designed for care of the elderly, patient monitoring and infant safety. It triggers an alarm if the person in bed experiences a seizure, severe restlessness, respiratory distress, is struggling to get up (or is struggling to get out of his straitjacket or handcuffs ;-) 

The radar tracks body movement amplitude, breathing and heart rate. If the combination spikes beyond the levels of normal "tossing and turning", it flags the `agitatedSleepState` as 'abnormal' (2) by sending an "abnormal struggling status report" message (0x8411)

This alert can be enabled or disabled with the library's succinctly-named `setAgitatedSleepMonitoringEnabled(bool enable)` method. I guess it only works if sleep monitoring is also enabled.


## What is the "Unoccupied timing status report" ?

In the manual, this is also referred to as "Timing status query in unoccupied status" and "Timing duration setting in unoccupied situation". So it is rather confusing.

Some say it is an alert that's issued if a bed or room remains unoccupied for longer than is expected. Perhaps the patient has run away, or passed away (we have been unable to test this feature ;-)

These messages are listed in the 'Sleep Monitoring' section of the manual. If it really was 'unoccupied for too long monitoring', then I would expect it to be in the 'Human Body Report' section (presence monitoring).

So I have assumed this is to do with sleep monitoring, and have called it 'nobodySleepingMonitoring'. Which means it detects when there's nobody sleeping for a long period, rather than nobody present for a long period. If I'm wrong, I'll rename it to 'unoccupied for too long monitoring' and release a software update before I resign. 

_TODO Evaluate this feature_


## Seeed Studio Windows Applications

Seeed Studio has two Windows applications for displaying data from the sensor. These both have nice graphical displays, and the 'new' version optionally shows the hexadecimal messages.

On the left is the old version (Human-Vital-Sign-Radar.exe), on the right is the 'new' version (MR60BHA1_new.exe).

<img height="300" alt="Windows Applications" src="images/mr60bha1-applications.jpg" />

These applications can be downloaded via links at the end of the Seeed Studio Wiki page, https://wiki.seeedstudio.com/Radar_MR60BHA1/. 

Unfortunately, neither of these apps allows you to configure the sensor, or even to display what the configuration actually is. 

And it would have been very nice if they had implemented the firmware update feature.

> [!NOTE]
> These EXE files do not have digital signatures (software signing certificates), or even the company name in the EXE file's Properties. They are both a staggering _72 Megabytes_ in size! I wonder what is in there? In comparison, _mumanchu_'s [MR24HPC1 mmWave Radar Configurator](https://muman.ch/muman/index.htm?muman-mr24hpc1-mmwave-sensor.htm#muman-mr24hpc1-user-manual) (MR24HPC1.exe), which does a lot more, is just 85KB (but it's a .NET application written in C#). \
> Because of this, I was not happy to run these applications on my development computer, so I ran them on an old laptop. They seemed to be ok. 



## Report Messages Sent After Power-up

When the sensor initializes after a power-up, it sends a lot of report messages before it is ready to start working. Most of these messages report the current configuration.

The very first message it sends is `init complete`, but this is sent just 514 milliseconds after the sensor was powered up. Most microcontroller code is still initializing at this time, so this message (and most of the other startup messages) will be lost. 

Many of the startup messages are undocumented, but it's easy to figure out what they are. See the comments in the source code.

Another problem I found is that commands sent to the sensor during the startup period are usually ignored - there is no response.

The solution used by this version of the library (which may not be the best solution) is not to communicate with the sensor for the first 5 seconds after power-up. `millis()` returns the number of milliseconds since the microcontroller was powered up, so it's easy to implement. The delay code is in `begin()`. The delay will do nothing if 5 seconds have already elapsed. To minimize the additional delay, do all the other initializations first. 

I also found that the very first inquiry message sent to the sensor always fails with 'no response', so retries are done if the sensor does not respond.

If a startup delay of 5 seconds is too long for your application, you could move `begin()` into `loop()` and execute it once after the 5 seconds have elapsed, `if (millis() >= 5000) ...`.

To keep you out of the pub for a while, here is a log of the startup messages before I realized what was going on...

```
MR60BHA1mmWave Started...

<<< 53 59 05 01 00 01 0F C2 54 43    <- sent just 514ms after power-up
<init complete>
<<< 53 59 85 00 00 01 01 33 54 43
Error: unknown 0x85 messsage
<<< 53 59 81 00 00 01 01 2F 54 43
Error: unknown 0x81 messsage
<<< 53 59 84 00 00 01 01 32 54 43
Error: unknown 0x84 messsage
<<< 53 59 84 13 00 01 00 44 54 43
Error: unknown 0x84 messsage
<<< 53 59 84 14 00 01 01 46 54 43
Error: unknown 0x84 messsage
<<< 53 59 80 00 00 01 01 2E 54 43
Error: unknown 0x80 messsage
<<< 53 59 84 0F 00 01 00 40 54 43
Error: unknown 0x84 messsage
<<< 53 59 02 02 00 08 30 2E 30 2E 31 00 00 00 A5 54 43
Error: unknown report messsage
<<< 53 59 02 04 00 10 47 36 30 53 4D 31 53 59 76 30 31 30 33 31 30 00 87 54 43
Error: unknown report messsage
<<< 53 59 02 03 00 05 52 36 30 41 00 AF 54 43
Error: unknown report messsage
<<< 53 59 84 15 00 01 3C 82 54 43
Error: unknown 0x84 messsage
<<< 53 59 80 01 00 01 00 2E 54 43
<<< 53 59 81 0B 00 01 01 3A 54 43
Error: unknown 0x81 messsage
<<< 53 59 80 02 00 01 00 2F 54 43
<<< 53 59 80 03 00 01 00 30 54 43
<<< 53 59 80 04 00 02 00 00 32 54 43
<<< 53 59 80 05 00 06 00 00 00 00 00 00 37 54 43
<<< 53 59 81 01 00 01 04 33 54 43
<<< 53 59 81 02 00 01 00 30 54 43
<<< 53 59 81 05 00 05 80 80 80 80 80 B7 54 43
<<< 53 59 85 02 00 01 00 34 54 43
<<< 53 59 85 05 00 05 80 80 80 80 80 BB 54 43
<<< 53 59 84 01 00 01 00 32 54 43
<<< 53 59 84 02 00 01 03 36 54 43
<<< 53 59 84 03 00 02 00 00 35 54 43
<<< 53 59 84 04 00 02 00 00 36 54 43
<<< 53 59 84 05 00 02 00 00 37 54 43
<<< 53 59 84 06 00 01 00 37 54 43
<<< 53 59 81 0B 00 01 00 39 54 43
Error: unknown 0x81 messsage
<<< 53 59 84 0C 00 08 01 03 00 00 00 00 00 00 48 54 43
<<< 53 59 84 0D 00 0C 00 00 00 00 00 00 00 00 00 00 00 00 49 54 43
<<< 53 59 84 0E 00 01 03 42 54 43
<<< 53 59 84 10 00 01 00 41 54 43
<<< 53 59 84 16 00 01 05 4C 54 43    <- sent 4108ms after power-up
Error: unknown 0x84 messsage
<<< 53 59 84 12 00 01 01 44 54 43    <- start of standard report messages
<<< 53 59 85 02 00 01 00 34 54 43
<<< 53 59 81 02 00 01 00 30 54 43
<<< 53 59 80 03 00 01 01 31 54 43
<<< 53 59 07 07 00 01 00 BB 54 43
<<< 53 59 80 04 00 02 00 00 32 54 43
<<< 53 59 80 02 00 01 02 31 54 43
<<< 53 59 81 01 00 01 03 32 54 43
<<< 53 59 80 04 00 02 00 00 32 54 43
<<< 53 59 80 05 00 06 00 00 00 00 00 00 37 54 43
<<< 53 59 81 01 00 01 03 32 54 43
<<< 53 59 80 01 00 01 01 2F 54 43
<<< 53 59 80 02 00 01 02 31 54 43
...
```


## References

The MicRadar website does not contain any accessible documents about the communications protocol (all useful files return '404'). So only the Seeed Studio documenation is referenced.

**Seeed Studio Manual for the latest version of the firmware** \
The communications protocol comes from this document \
https://files.seeedstudio.com/wiki/60GHzradar/new_res/MR60BHA1_userManual_V2.3.pdf

Seeed Studio Wiki for the MR60BHA1 \
https://wiki.seeedstudio.com/Radar_MR60BHA1/

MicRadar R60ABD1 page \
All links to useful documentation return a '404' \
https://www.micradar.cn/en/prodetails-26.html

**Seeed Studio Library** \
The official library has no configuration methods, and I suspect that `recvRadarBytes()` will fail if the response message contains a 0x43 (MESSAGE_END2) byte in the data. \
https://github.com/limengdu/Seeed-Studio-MR60BHA1-Sensor

**The Visual Micro Extension for Microsoft Visual Studio 2026 Community Edition** \
This is recommended for Arduino-style program development. It provides excellent editing and debugging features if you have ST-LINK, Atmel-ICE, SWD or JTAG hardware. \
https://www.visualmicro.com/

<!-- A Comparison of 24GHz and 60GHz Millimetre Wave Radar Sensors \
https://www.theseus.fi/server/api/core/bitstreams/ad3a7ef9-6b13-47f0-80aa-d924e7f0bed5/content
-->


## Revision History

| Date       | Version  | Notes      |
|:---------- |:---------| :--------- |
| 2026.12.12 | 0.0.0    | Preliminary, testing in progress... |


<br/>

## Joke of the Week

Did you sleep well?

_I don't know. I was asleep._

