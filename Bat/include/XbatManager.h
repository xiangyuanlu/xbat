#pragma once;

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

    void getXbus();

    bool sleepStatus_;
    shared_ptr<Group> groups_[16];
    shared_ptr<Xbus> xbus_[4];
};

//初始化流程：从配置文件中读取组的配置信息，创建组对象

