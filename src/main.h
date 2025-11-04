#pragma once

#define ON HIGH
#define OFF LOW

#include <WiFi.h>
// #include <FS.h>
// #include <SPIFFS.h>
#include "Preferences.h"
#include "SoftwareSerial.h"
#include <ESP32Ticker.h>
#include <Bounce2.h>
#include <ModbusRTU.h>
#include <ModbusIP_ESP8266.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <AsyncElegantOTA.h>
#include "Out.h"
#include "Nextion.h"

Preferences flash;
AsyncWebServer server(80);

#define RXDNEX 23 // плата в теплице
#define TXDNEX 22 // плата в теплице

#define RXDMASTER 25
#define TXDMASTER 33

// цвет на экране
const double LIGHT = 57048;
const double RED = 55688;
const double GREEN = 2016;
const double BLUE = 1566;

const String VER = "Ver - 1.1.0. Date - " + String(__DATE__) + "\r";
int IDSLAVE = 22; // адрес в сети Modbus

String ssid = "yastrebovka";
String password = "zerNo32_";
// String ssid = "Home-RP";
// String password = "12rp1974";

SoftwareSerial SerialNextion;
Ticker tickerWiFiConnect;
Ticker tickerUpdate;

enum
{
  sol1_activ = 100, //  выбор  полива зона 1
  sol2_activ,       //  выбор  полива зона 2
  sol3_activ,       //  выбор  полива зона 3
  sol4_activ,       //  выбор  полива зона 4
  sol1_duration,       //  оставшееся время работы полива 1
  sol2_duration,       //  оставшееся время работы полива 2
  sol3_duration,       //  оставшееся время работы полива 3
  sol4_duration,       //  оставшееся время работы полива 4
  sol1_state,       //  режим работы полива 1
  sol2_state,       //  режим работы полива 2
  sol3_state,       //  режим работы полива 3
  sol4_state,       //  режим работы полива 4
  mode,
  set1,             //  уставка настройки времени I
  set2,             //  уставка настройки времени II
  set3,             //  уставка настройки времени III
  timer,            //  выбранное время полива
  HOLDING_REGS_SIZE //  leave this one
};

enum
{
  edit_flag = 300,
  edit_sol_activ, //  выбор зон полива (xxxx)
  edit_set,       //  выбор уставки настройки времени (0 - I, 1 - II, 2 - III)
  edit_mode,      //  режим работы полива (0 - стоп, 1 - старт, 2 - пауза)

  edit_HOLDING_REGS_SIZE //  leave this one
};

unsigned long timesendnextion;
const unsigned long TIME_UPDATE = 1000;
long updateNextion;
String pageNextion = "p0";
int counterMBRead = 0;
int duration = 0;
int maxSprinklerCount = 16;             // максимально разрешенное кол-во работающих форсунок
std::vector<Out *> bufIrrigation{};  // буфер очереди зон для полива
std::vector<Out *> workIrrigation{}; // буфер работающих зон для полива
std::vector<Out *> bufActiv{}; // буфер активированных зон для полива

TaskHandle_t Task_turningOnIrrigation;

ModbusRTU slave;
ModbusIP slaveWiFi;
Nextion hmi(SerialNextion);

Out sol1(GPIO_NUM_12, 1);
Out sol2(GPIO_NUM_13, 2);
// Out sol2(GPIO_NUM_4, 2);
Out sol3(GPIO_NUM_14, 3);
Out sol4(GPIO_NUM_27, 4);

void pageNextion_p0();
void pageNextion_p1();

void saveOutModBusArr();
void update_mbmaster();
void update_WiFiConnect();
void controlScada();
String calculateTimeWork();
String calculateTimeLeft(unsigned long timeleft);
uint16_t calculateTimeLeftMB(unsigned long timeleft);
void myStart();
void myPause();
void myStop();
void myActiv(String data);
void myActiv(int data);
std::vector<int> parsDataSetting(String &data);
void applyingSettings(std::vector<int> setiing);
void turningOnIrrigation();
// Event Occurs when response comes from HMI
void onHMIEvent(String messege, String data, String response);