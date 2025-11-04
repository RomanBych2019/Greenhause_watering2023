/*
 * DWIN DGUS DWIN Libabry for Arduino Uno | ESP32
 * This Library Supports all Basic Function
 * Created by Tejeet ( tejeet@dwin.com.cn )
 * Please Checkout Latest Offerings FROM DWIN
 * Here : https://www.dwin-global.com/
 */

#pragma once

#include <SoftwareSerial.h>

#define NEXTION_DEFAULT_BAUD_RATE 19200
#define ARDUINO_RX_PIN 10
#define ARDUINO_TX_PIN 11

class NEXTION
{

public:
    // Using ESP32 Board
    NEXTION(HardwareSerial &port, uint8_t receivePin, uint8_t transmitPin, long baud = NEXTION_DEFAULT_BAUD_RATE);
    NEXTION(HardwareSerial *port, uint8_t receivePin, uint8_t transmitPin, long baud = NEXTION_DEFAULT_BAUD_RATE) : NEXTION(*port, receivePin, transmitPin, baud){};

    // PUBLIC Methods

    void echoEnabled(bool enabled);
    // Listen Touch Events & Messeges from HMI
    void listen();
    // Get Version
    double getHWVersion();
    // restart HMI
    void restartHMI();
    // set Perticulat Page
    void setPage(byte pageID);
    // get Current Page ID
    byte getPage();
    // set LCD Brightness
    void setBrightness(byte pConstrast);
    // set LCD BrisetVPghtness
    byte getBrightness();
    // set Data on VP Address
    void setText(long address, String textData);
    // set Byte on VP Address
    void setVP(long address, byte data);

    void sendInt(long address, int data);

    // Get Current Int Adress
    byte getInt(long address);

    // beep Buzzer for 1 sec
    void beepHMI();
    // Callback Function
    typedef void (*hmiListner)(String address, int lastByte, String messege, String response);

    // CallBack Method
    void hmiCallBack(hmiListner callBackFunction);

private:
#ifndef ESP32
    SoftwareSerial *localSWserial = nullptr;
#endif

    Stream *_nextionSerial; // NEXTIONSerial interface
    bool _isSoft;           // Is serial interface software
    long _baud;             // NEXTION HMI Baud rate
    bool _echo;             // Response Command Show
    bool _isConnected;      // Flag set on successful communication

    bool cbfunc_valid;
    hmiListner listnerCallback;

    void init(Stream *port, bool isSoft);
    byte readCMDLastByte();
    String readNEXTION();
    String handle();
    String checkHex(byte currentNo);
    void flushSerial();

    void NEXTION::send(String dev) const;
    void NEXTION::send(String dev, double data) const;
    void NEXTION::send(String dev, String data) const;

    void sendEnd() const;
};
