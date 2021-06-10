#pragma once;
#include <functional>

#include <Transfer/Xbus.h>
#include <cinatra/nlohmann_json.hpp>

#define XBAT_MAX_GROUP_NUM 16 //从0开始
#define XBAT_MAX_XBUS_NUM 4  //从0开始

using json = nlohmann::json;
using namespace std;

class XbatManager {
public:
    static XbatManager& GetInstance();
private:
    XbatManager();
    ~XbatManager();
    XbatManager(const XbatManager&) = delete;
    XbatManager& operator=(const XbatManager&) = delete;

public:
    bool setSleepStatus(bool status);

    void addGroup();
    void modGroup();
    void delGroup();

    shared_ptr<Xbus> getXbus(int id);

    bool sleepStatus_;

//    shared_ptr<Group> groups_[16];
    shared_ptr<Xbus> xbus_[XBAT_MAX_XBUS_NUM];
};

//初始化流程：从配置文件中读取组的配置信息，创建组对象

