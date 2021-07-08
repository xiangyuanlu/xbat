#pragma once

namespace Xbat {

class AlarmManager {
private:
    AlarmManager();

    ~AlarmManager();

    AlarmManager(const AlarmManager &) = delete;

    AlarmManager &operator=(const AlarmManager &) = delete;

public:
    static AlarmManager &GetInstance();

    void GetRealTimeAlarm();

    void GetHistoryAlarm();

    void AddAlarm();

    void ResAlarm();

    int GetAlarmTime();

    int SetAlarmTime(int time);

private:
    int alarmTime_;
};

}