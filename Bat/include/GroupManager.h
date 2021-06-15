#pragma once;
#include <functional>

#include <Group.h>
#include <cinatra/nlohmann_json.hpp>

#define XBAT_MAX_GROUP_NUM 16 //从0开始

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
    bool SetSleepStatus(bool status);

    int AddGroup();

    int ModGroup();

    int DelGroup();

    int DelGroupByPort();

    void GetISensor(int port, int group);

    void GetVSensor(int port, int group);

    void GetGroupByPort(int port);

    shared_ptr<Group> GetGroup(int id);

    bool sleepStatus_;

    shared_ptr<Group> groups_[XBAT_MAX_GROUP_NUM];
};
}
//初始化流程：从配置文件中读取组的配置信息，创建组对象

