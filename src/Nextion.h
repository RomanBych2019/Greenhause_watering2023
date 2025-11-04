#pragma once

#include <Arduino.h>
#include <string>

#include "SoftwareSerial.h"

#define CMD_READ_TIMEOUT 50
#define READ_TIMEOUT 50

#define MIN_ASCII 32
#define MAX_ASCII 255

class Nextion
{
private:
    SoftwareSerial *_nextionSerial;
    bool _echo; // Response Command Show
    // Callback Function
    typedef void (*hmiListner)(String messege, String date, String response);
    hmiListner listnerCallback;
    SemaphoreHandle_t nexton_mutex;

public:
    Nextion(SoftwareSerial &port) : _nextionSerial(&port) {}

    void echoEnabled(bool echoEnabled)
    {
        _echo = echoEnabled;
        nexton_mutex = xSemaphoreCreateMutex();
    }

    // SET CallBack Event
    void hmiCallBack(hmiListner callBack)
    {
        listnerCallback = callBack;
    }

    void operator()(String data) const
    {
        send(data);
    }

    void operator()(String dev, double data) const
    {
        send(dev, data);
    }

    void operator()(String dev, String data) const
    {
        send(dev, data);
    }

    // Listen For incoming callback event from HMI
    void listen()
    {
        handle();
    }

private:
    // отправка на Nextion
    void send(String dev) const
    {
        _nextionSerial->print(dev); // Отправляем данные dev(номер экрана, название переменной) на Nextion
        sendEnd();
    }
    void send(String dev, double data) const
    {
        _nextionSerial->print(dev + "=");
        _nextionSerial->print(data, 0);
        sendEnd();
    }
    void send(String dev, String data) const
    {
        _nextionSerial->print(dev + "=\"");
        _nextionSerial->print(data + "\"");
        sendEnd();
    }
    void sendEnd() const
    {
        _nextionSerial->write(0xff);
        _nextionSerial->write(0xff);
        _nextionSerial->write(0xff);
    }

    String readNEXTION()
    {
        //* This has to only be enabled for Software serial

        String resp;
        unsigned long startTime = millis(); // Start time for Timeout

        while ((millis() - startTime < READ_TIMEOUT))
        {
            if (_nextionSerial->available() > 0)
            {
                int c = _nextionSerial->read();
                resp.concat(" " + String(c, HEX));
            }
        }
        if (_echo)
        {
            Serial.println("->> " + resp);
        }
        return resp;
    }

    String checkHex(byte currentNo)
    {
        if (currentNo < 10)
        {
            return "0" + String(currentNo, HEX);
        }
        return String(currentNo, HEX);
    }

    String handle()
    {
        String response;
        String messege;
        String date;
        bool charEquals = false;
        unsigned long startTime = millis();
        while ((millis() - startTime < CMD_READ_TIMEOUT))
        {
            while (_nextionSerial->available())
            {
                int inc = _nextionSerial->read();
                response.concat(checkHex(inc) + " ");
                if (inc == 0x23)
                {
                    messege.clear();
                    date.clear();
                    // response.clear();
                    charEquals = false;
                }
                else if (inc == 0x0A)
                {
                    if (_echo)
                    {
                        Serial.println("OnEvent : [ M : " + messege + " | D : " + date + " | R : " + response + " ]");
                    }

                    listnerCallback(messege, date, response);
                    messege.clear();
                    date.clear();
                    charEquals = false;
                }
                else
                {
                    if (inc < MAX_ASCII && inc > MIN_ASCII)
                    {
                        if (!charEquals)
                        {
                            if (char(inc) == '=')
                            {
                                charEquals = true;
                                date.clear();
                            }
                            else
                            {
                                messege += char(inc);
                            }
                        }
                        else
                        {
                            date += char(inc);
                        }
                    }
                    else
                    {
                        messege.clear();
                        date.clear();
                        charEquals = false;
                    }
                }
                delay(10);
            }
            return response;
        }
        return response;
    }

    byte readCMDLastByte()
    {
        //* This has to only be enabled for Software serial
        ((SoftwareSerial *)_nextionSerial)->listen(); // Start software serial listen

        byte lastByte = -1;
        unsigned long startTime = millis(); // Start time for Timeout
        while ((millis() - startTime < CMD_READ_TIMEOUT))
        {
            while (_nextionSerial->available() > 0)
            {
                lastByte = _nextionSerial->read();
                delay(10);
            }
        }
        return lastByte;
    }

    void flushSerial()
    {
        Serial.flush();
        _nextionSerial->flush();
    }
};