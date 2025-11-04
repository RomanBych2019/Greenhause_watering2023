#pragma once
#include <Arduino.h>
class Out
{
private:
    int _pin = 0;
    int _id = 0;
    unsigned long _timeEnd = 0, _duration = 0, _timeLeft = 0;
    bool _isAcive = false;
    int _sprinklerCount = 4; // кол-во разбрызгивателей на линии

    void state(int state)
    {
        digitalWrite(_pin, state);
    }

public:
    enum
    {
        _OFF,
        _ON,
        _PAUSE,
        _END,
    } _mode;

    Out(int pin, int id = 0) : _pin(pin), _id(id) // конструктор для выходов на плате
    {
        pinMode(pin, OUTPUT);
        _mode = _OFF;
    }

    void setSprinklerCount(int count)
    {
        _sprinklerCount = count;
    }
    int getsprinklerCount() const
    {
        return _sprinklerCount;
    }
    int getID()
    {
        return _id;
    }

    // возращение статуса пина
    int getState() const
    {
        return digitalRead(_pin);
    }

    // возращение режима
    int getMode()
    {
        return _mode;
    }

    bool isActive() const
    {
        return _isAcive;
    }

    void setActive(bool state)
    {
        _isAcive = state;        
    }

    // включение
    void on(unsigned long duration)
    {
        if (_isAcive)
        {
            if (_mode == _OFF)
            {
                _duration = duration;
                _mode = _ON;
                _timeLeft = 0;
                state(_mode);
            }
            else if (_mode == _PAUSE)
            {
                _duration = _timeLeft;
                _mode = _ON;
                state(_mode);
            }
            _timeEnd = millis() + _duration;
        }
    }

    // выключение
    void off()
    {
        _mode = _OFF;
        state(OFF);
        _timeLeft = 0;
    }

    // пауза
    void pause()
    {
        if (_mode == _ON)
        {
            _mode = _PAUSE;
            state(OFF);
        }
    }

    void update()
    {
        if (_mode == _ON)
        {
            if (_timeEnd <= millis())
            {
                state(OFF);
                _mode = _OFF;
                _timeLeft = -1;
                return;
            }
            _timeLeft = _timeEnd - millis();
        }
    }

    unsigned long getTimeLeft() const
    {
        return _timeLeft;
    }
};