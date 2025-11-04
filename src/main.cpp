
#include "main.h"
#include <TimeUtil.h>

void setup()
{
  pinMode(GPIO_NUM_2, OUTPUT);

  Serial.begin(115200);
  Serial.print(__DATE__);
  SerialNextion.begin(9600, SWSERIAL_8N1, RXDNEX, TXDNEX, false);

  hmi.echoEnabled(true);
  hmi.hmiCallBack(onHMIEvent);
  delay(10);
  hmi("rest");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  WiFi.setHostname("Water");

  int counter_WiFi = 0;
  while (WiFi.status() != WL_CONNECTED && counter_WiFi < 10)
  {
    delay(500);
    counter_WiFi++;
  }

  if (WiFi.status() != WL_CONNECTED)
  {
    String ssid = "yastrebovka";
    String password = "zerNo32_";
    WiFi.begin(ssid.c_str(), password.c_str());
    counter_WiFi = 0;
    while (WiFi.status() != WL_CONNECTED && counter_WiFi < 10)
    {
      delay(500);
      counter_WiFi++;
    }
  }
  Serial.printf("Connect to:\t");
  Serial.println(ssid);
  Serial.printf("IP address:\t");
  Serial.println(WiFi.localIP());

  if (WiFi.status() == WL_CONNECTED)
  {
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
              { request->send(200, "text/plain", "Greenhaus water.\n" + VER + calculateTimeWork() + "\nRSSI: " + String(WiFi.RSSI())); });

    AsyncElegantOTA.begin(&server); // Start ElegantOTA
    server.begin();
  }

  slaveWiFi.slave(IDSLAVE);
  slaveWiFi.begin();

  tickerWiFiConnect.attach_ms(600000, update_WiFiConnect); // таймер проверки соединения WiFi (раз в 10 минут)

  flash.begin("eerom", false);
  sol1.setSprinklerCount(flash.getInt("sprcount1", 4));
  sol2.setSprinklerCount(flash.getInt("sprcount2", 4));
  sol3.setSprinklerCount(flash.getInt("sprcount3", 4));
  sol4.setSprinklerCount(flash.getInt("sprcount4", 4));
  maxSprinklerCount = flash.getInt("sprcountmax", 4);
  Serial2.begin(19200); // Modbus Slave
  String incStr;

  for (int i = edit_flag; i < edit_HOLDING_REGS_SIZE; i++)
    slaveWiFi.addHreg(i);

  for (int i = sol1_activ; i < HOLDING_REGS_SIZE; i++)
    slaveWiFi.addIreg(i);
  updateNextion = millis();
}
void loop()
{
  saveOutModBusArr();
  turningOnIrrigation();
  controlScada();
  hmi.listen();
  slaveWiFi.task();

  for (auto sol : workIrrigation)
    sol->update();

  if (millis() > updateNextion)
  {
    if (pageNextion == "p0")
    {
      pageNextion_p0();
    }
    else if (pageNextion == "p1")
      pageNextion_p1();
    updateNextion = millis() + 333;
    digitalWrite(GPIO_NUM_2, !digitalRead(GPIO_NUM_2));
  }
}

// заполнение таблицы для передачи (протокол Modbus)
void saveOutModBusArr()
{
  // для SCADA

  slaveWiFi.Ireg(sol1_activ, sol1.isActive());
  slaveWiFi.Ireg(sol2_activ, sol2.isActive());
  slaveWiFi.Ireg(sol3_activ, sol3.isActive());
  slaveWiFi.Ireg(sol4_activ, sol4.isActive());

  if (sol1.isActive())
    slaveWiFi.Ireg(sol1_duration, calculateTimeLeftMB(sol1.getTimeLeft()));
  else
    slaveWiFi.Ireg(sol1_duration, 0);
  if (sol2.isActive())
    slaveWiFi.Ireg(sol2_duration, calculateTimeLeftMB(sol2.getTimeLeft()));
  else
    slaveWiFi.Ireg(sol2_duration, 0);
  if (sol3.isActive())
    slaveWiFi.Ireg(sol3_duration, calculateTimeLeftMB(sol3.getTimeLeft()));
  else
    slaveWiFi.Ireg(sol3_duration, 0);
  if (sol4.isActive())
    slaveWiFi.Ireg(sol4_duration, calculateTimeLeftMB(sol4.getTimeLeft()));
  else
    slaveWiFi.Ireg(sol4_duration, 0);

  slaveWiFi.Ireg(sol1_state, sol1.getMode());
  slaveWiFi.Ireg(sol2_state, sol2.getMode());
  slaveWiFi.Ireg(sol3_state, sol3.getMode());
  slaveWiFi.Ireg(sol4_state, sol4.getMode());

  slaveWiFi.Ireg(set1, flash.getInt("set1", 5));
  slaveWiFi.Ireg(set2, flash.getInt("set2", 20));
  slaveWiFi.Ireg(set3, flash.getInt("set3", 40));

  if (sol1.getState() || sol2.getState() || sol3.getState() || sol4.getState()) // Старт
  {
    slaveWiFi.Ireg(mode, Out::_ON);
  }
  else if (sol1.getMode() == Out::_PAUSE || sol2.getMode() == Out::_PAUSE || sol3.getMode() == Out::_PAUSE || sol4.getMode() == Out::_PAUSE) // Пауза
  {
    slaveWiFi.Ireg(mode, Out::_PAUSE);
  }
  else
  {
    slaveWiFi.Ireg(mode, Out::_OFF);
  }
  slaveWiFi.Ireg(timer, duration / 60000);
}

void update_WiFiConnect()
{
  /*----настройка Wi-Fi---------*/
  int counter_WiFi = 0;

  while (WiFi.status() != WL_CONNECTED && counter_WiFi < 10)
  {
    WiFi.disconnect();
    WiFi.reconnect();
    counter_WiFi++;
    delay(1000);
  }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("Connect to:\t%s\n", ssid);
  else
    Serial.printf("Dont connect to: %s\n", ssid);
}

/*--------------------------------------- изменения параметров с компьютера ------------------------------------*/
void controlScada()
{
  if (slaveWiFi.Hreg(edit_flag))
  {
    slaveWiFi.Hreg(edit_flag, 0);
    myActiv(slaveWiFi.Hreg(edit_sol_activ));
    if (bufIrrigation.empty() && workIrrigation.empty())
      switch (slaveWiFi.Hreg(edit_set))
      {
      case 0:
        duration = flash.getInt("set1", 5) * 60000;
        hmi("p0.bt0.val", 1);
        hmi("p0.bt1.val", 0);
        hmi("p0.bt2.val", 0);
        break;
      case 1:
        duration = flash.getInt("set2", 20) * 60000;
        hmi("p0.bt0.val", 0);
        hmi("p0.bt1.val", 1);
        hmi("p0.bt2.val", 0);
        break;
      case 2:
        duration = flash.getInt("set3", 40) * 60000;
        hmi("p0.bt0.val", 0);
        hmi("p0.bt1.val", 0);
        hmi("p0.bt2.val", 1);
        break;
      }
    switch (slaveWiFi.Hreg(edit_mode))
    {
    case Out::_ON:
      myStart();
      break;
    case Out::_PAUSE:
      myPause();
      break;
    default:
      myStop();
      break;
    }
  }
}

String calculateTimeWork()
{
  String str = "\nDuration of work: ";
  unsigned long currentMillis = millis();
  unsigned long seconds = currentMillis / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  unsigned long days = hours / 24;
  currentMillis %= 1000;
  seconds %= 60;
  minutes %= 60;
  hours %= 24;

  if (days > 0)
  {
    str += String(days) + " d ";
    str += String(hours) + " h ";
    str += String(minutes) + " min ";
  }
  else if (hours > 0)
  {
    str += String(hours) + " h ";
    str += String(minutes) + " min ";
  }
  else if (minutes > 0)
    str += String(minutes) + " min ";
  str += String(seconds) + " sec";
  return str;
}

String calculateTimeLeft(unsigned long timeleft)
{
  if (timeleft == 0)
    timeleft = duration;
  else if (timeleft == -1)
    timeleft = 0;

  unsigned long seconds = timeleft / 1000;
  unsigned long minutes = seconds / 60;
  seconds %= 60;
  minutes %= 60;
  String res;
  if (minutes > 0)
  {
    res = String(minutes) + ":";
  }
  else
  {
    res = "0:";
  }
  if (seconds > 9)
    res += String(seconds);
  else
    res += "0" + String(seconds);
  return res;
}

uint16_t calculateTimeLeftMB(unsigned long timeleft)
{
  if (timeleft == 0)
    return duration / 1000;
  else if (timeleft == -1)
    return 0;
  else
    return timeleft / 1000;
}

// вывод данных экран 1
void pageNextion_p0()
{
  // if (sol1.getState() || sol2.getState() || sol3.getState() || sol4.getState()) // Старт
  if (sol1.getMode() == Out::_ON || sol2.getMode() == Out::_ON || sol3.getMode() == Out::_ON || sol4.getMode() == Out::_ON) // Старт
  {
    hmi("bt3.val", 1);
    hmi("bt4.val", 0);
    hmi("vis m0,1");
    hmi("vis m1,1");
    hmi("vis m2,1");
  }
  else if (sol1.getMode() == Out::_PAUSE || sol2.getMode() == Out::_PAUSE || sol3.getMode() == Out::_PAUSE || sol4.getMode() == Out::_PAUSE) // Пауза
  {
    hmi("bt3.val", 0);
    hmi("bt4.val", 1);
  }
  else // Стоп
  {
    hmi("bt3.val", 0);
    hmi("bt4.val", 0);
    hmi("vis m0,0");
    hmi("vis m1,0");
    hmi("vis m2,0");
  }
  // вывод уставок времени
  hmi("p2.n0.val", flash.getInt("set1", 5));
  hmi("p2.n1.val", flash.getInt("set2", 20));
  hmi("p2.n2.val", flash.getInt("set3", 40));
  hmi("p2.select0.val", sol1.getsprinklerCount() - 4);
  hmi("p2.select1.val", sol2.getsprinklerCount() - 4);
  hmi("p2.select2.val", sol3.getsprinklerCount() - 4);
  hmi("p2.select3.val", sol4.getsprinklerCount() - 4);
  hmi("p2.select4.val", maxSprinklerCount - 12);

  //  вывод индикаторов работы
  hmi("b0.picc", sol1.getState() ? 1 : sol1.getMode() == Out::_PAUSE ? 3
                                                                     : 0);
  hmi("b1.picc", sol2.getState() ? 1 : sol2.getMode() == Out::_PAUSE ? 3
                                                                     : 0);
  hmi("b2.picc", sol3.getState() ? 1 : sol3.getMode() == Out::_PAUSE ? 3
                                                                     : 0);
  hmi("b3.picc", sol4.getState() ? 1 : sol4.getMode() == Out::_PAUSE ? 3
                                                                     : 0);

  //  вывод таймера времени
  // if (!sol1.getMode() == Out::_OFF)
  if (sol1.isActive())
    hmi("b0.txt", calculateTimeLeft(sol1.getTimeLeft()));
  else
    hmi("b0.txt", "");
  if (sol2.isActive())
    hmi("b1.txt", calculateTimeLeft(sol2.getTimeLeft()));
  else
    hmi("b1.txt", "");
  if (sol3.isActive())
    hmi("b2.txt", calculateTimeLeft(sol3.getTimeLeft()));
  else
    hmi("b2.txt", "");
  if (sol4.isActive())
    hmi("b3.txt", calculateTimeLeft(sol4.getTimeLeft()));
  else
    hmi("b3.txt", "");

  hmi("bt0.txt", flash.getInt("set1", 5));
  hmi("bt1.txt", flash.getInt("set2", 20));
  hmi("bt2.txt", flash.getInt("set3", 40));

  if (!bufActiv.empty())
  {
    auto result = std::find(bufActiv.begin(), bufActiv.end(), &sol1);
    if (result != bufActiv.end())
      hmi("r0.val", 1);
    else
      hmi("r0.val", 0);

    result = std::find(bufActiv.begin(), bufActiv.end(), &sol2);
    if (result != bufActiv.end())
      hmi("r1.val", 1);
    else
      hmi("r1.val", 0);

    result = std::find(bufActiv.begin(), bufActiv.end(), &sol3);
    if (result != bufActiv.end())
      hmi("r2.val", 1);
    else
      hmi("r2.val", 0);

    result = std::find(bufActiv.begin(), bufActiv.end(), &sol4);
    if (result != bufActiv.end())
      hmi("r3.val", 1);
    else
      hmi("r3.val", 0);
  }
}

// вывод данных экран 2
void pageNextion_p1()
{
  if (WiFi.status() == WL_CONNECTED)
    hmi("t0.txt", "Mb adress: " + String(IDSLAVE) + " | " + "\nRSSI: " + String(WiFi.RSSI()) + " | " + WiFi.localIP().toString());
  else
    hmi("t0.txt", "");
}

// Event Occurs when response comes from HMI
void onHMIEvent(String messege, String data, String response)
{
  if (messege == "start")
  {
    myStart();
  }
  if (messege == "isActiv")
  {
    myActiv(data);
  }
  else if (messege == "stop")
  {
    myStop();
  }
  else if (messege == "pause")
  {
    switch (data.toInt())
    {
    case 1:
      sol1.pause();
      break;
    case 2:
      sol2.pause();
      break;
    case 3:
      sol3.pause();
      break;
    case 4:
      sol4.pause();
      break;
    default:
      myPause();
      break;
    }
  }
  else if (messege == "set")
  {
    duration = flash.getInt((messege + data).c_str(), 10) * 60000;
  }
  else if (messege == "ustset")
  {
    applyingSettings(parsDataSetting(data));
  }
  else if (messege == "page2")
  {
    pageNextion = "p1";
  }
  else if (messege == "page0")
  {
    pageNextion = "p0";
  }
}

std::vector<int> parsDataSetting(String &data)
{
  std::vector<int> settings{};
  String st = "";
  for (auto ch : data)
  {
    if (ch == '.')
    {
      settings.push_back(st.toInt());

      st = "";
    }
    else
      st += ch;
  }
  settings.push_back(st.toInt());
  return settings;
}

void applyingSettings(std::vector<int> setiing)
{
  if (setiing.size() < 8)
    return;
  flash.putInt("set1", setiing.at(0));
  flash.putInt("set2", setiing.at(1));
  flash.putInt("set3", setiing.at(2));

  flash.putInt("sprcount1", setiing.at(3));
  flash.putInt("sprcount2", setiing.at(4));
  flash.putInt("sprcount3", setiing.at(5));
  flash.putInt("sprcount4", setiing.at(6));
  flash.putInt("sprcountmax", setiing.at(7));

  sol1.setSprinklerCount(setiing.at(3));
  sol2.setSprinklerCount(setiing.at(4));
  sol3.setSprinklerCount(setiing.at(5));
  sol4.setSprinklerCount(setiing.at(6));
  maxSprinklerCount = setiing.at(7);
}

void myStart()
{
  // формирование вектора зон для полива (по флагу Активность)
  if (bufIrrigation.empty() && workIrrigation.empty())
  {
    if (sol1.isActive())
    {
      bufIrrigation.push_back(&sol1);
      bufActiv.push_back(&sol1);
    }
    if (sol2.isActive())
    {
      bufIrrigation.push_back(&sol2);
      bufActiv.push_back(&sol2);
    }
    if (sol3.isActive())
    {
      bufIrrigation.push_back(&sol3);
      bufActiv.push_back(&sol3);
    }
    if (sol4.isActive())
    {
      bufIrrigation.push_back(&sol4);
      bufActiv.push_back(&sol4);
    }
  }
  else
  {
    for (auto sol : workIrrigation)
      if (sol->getMode() == Out::_PAUSE)
        sol->on(duration);
  }
}

void turningOnIrrigation()
{
  unsigned long t = millis();
  if (bufIrrigation.size() || workIrrigation.size())
  {
    int sum = 0;
    // подсчет кол-ва работающих форсунок
    for (auto sol : workIrrigation)
    {
      sum += sol->getsprinklerCount();
    }

    // добавление зоны в буфер работающих зон
    auto it = bufIrrigation.begin();
    for (auto sol : bufIrrigation)
    {
      if (sum + sol->getsprinklerCount() <= maxSprinklerCount)
      {
        workIrrigation.push_back(sol);
        workIrrigation.back()->on(duration);
        bufIrrigation.erase(it);
        sum += sol->getsprinklerCount();
        break;
      }
      ++it;
    }
    // удаление зоны из буфера работающих зон
    it = workIrrigation.begin();
    for (auto sol : workIrrigation)
    {
      if (sol->getMode() == Out::_OFF)
      {
        workIrrigation.erase(it);
        break;
      }
      ++it;
    }
  }
}

void myPause()
{
  for (auto sol : workIrrigation)
  {
    sol->pause();
  }
}

void myStop()
{
  bufIrrigation.clear();
  bufActiv.clear();
  for (auto sol : workIrrigation)
    sol->off();
  workIrrigation.clear();
}

void myActiv(String data)
{
  sol1.setActive(data.toInt() & 1);
  sol2.setActive(data.toInt() & 2);
  sol3.setActive(data.toInt() & 4);
  sol4.setActive(data.toInt() & 8);
}

void myActiv(int data)
{
  sol1.setActive(data & 1);
  sol2.setActive(data & 2);
  sol3.setActive(data & 4);
  sol4.setActive(data & 8);
}
