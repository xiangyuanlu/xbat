#pragma once

#include <Group.h>
#include <cinatra/nlohmann_json.hpp>
#include <XbatDefine.h>

using json = nlohmann::json;
using namespace std;

namespace Xbat {

class GroupManager {
public:
    static GroupManager &GetInstance();

private:
    GroupManager();

    ~GroupManager();

    GroupManager(const GroupManager &) = delete;

    GroupManager &operator=(const GroupManager &) = delete;

public:
    int SetSleepStatus(int status, bool isBreak);

    int AddGroup(int groupId);

    int DelGroup(int groupId);

    shared_ptr<Group> GetGroup(int id);
    //从modbus地址找到该寄存器对应电池，所属的组。
    shared_ptr<Battery> FindBatteryByIdx(int batIndex);

    void UpdateMetric(int mod);

    shared_ptr<Group> groups_[XBAT_MAX_GROUP_NUM];
};
}
//初始化流程：从配置文件中读取组的配置信息，创建组对象

