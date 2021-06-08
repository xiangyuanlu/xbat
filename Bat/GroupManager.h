//
// Created by wuzhixi on 2021/6/2.
//

#ifndef XBAT_V3_1_GROUPMANAGER_H
#define XBAT_V3_1_GROUPMANAGER_H
class Group;
class GroupManager {
    void inst();//单例模块式
    void init();
    bool setSleepStatus(bool status);

    void addGroup();
    void modGroup();
    void delGroup();

    void getXbus();
    void delXbus();

    bool sleepStatus_;
    shared_ptr<Group> groups_[16];
    shared_ptr<Xbus> xbus_[4];
};

//初始化流程：从配置文件中读取组的配置信息，创建组对象
#endif //XBAT_V3_1_GROUPMANAGER_H
