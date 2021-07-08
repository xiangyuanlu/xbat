#include <AlarmManager.h>
#include <ConfigSystem.h>

using namespace Xbat::Config;

namespace Xbat {

AlarmManager::AlarmManager() {
    auto& config = ConfigSystem::GetInstance();
    alarmTime_ = config.GetAlarmTime();
}

AlarmManager::~AlarmManager() {}

AlarmManager &AlarmManager::GetInstance() {
    static AlarmManager alarm;
    return alarm;
}

int AlarmManager::GetAlarmTime() {
    return alarmTime_;
}

int AlarmManager::SetAlarmTime(int time) {
    alarmTime_ = time;
    auto& config = ConfigSystem::GetInstance();
    config.SetAlarmTime(time);
    return 0;
}

}