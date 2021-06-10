////
//// Created by wuzhixi on 2021/6/2.
////
//
//#ifndef XBAT_V3_1_FIRMWAREMANAGER_H
//#define XBAT_V3_1_FIRMWAREMANAGER_H
//class FirmwareManager {
//private:
//    FirmwareManager();
//    ~FirmwareManager();
//    FirmwareManager(const FirmwareManager&) = delete;
//    FirmwareManager& operator=(const FirmwareManager&) = delete;
//
//private:
//    char buffer_[128 * 1024];
//    char tmpBuffer_[256];
//    int fileSize_ = 0;
//    int version_ = 0;
//    int fileCRC_ = 0;
//
//    int frameNum_ = 0;
//    char fileType_ = 0x01;
//
//    int port_;//记录升级端口号
//    int addr_ = -1;//记录升级地址
//    int type_;
//    mutex mutex_;
//    list<std::tuple<int, int, int>> resultList_;
//public:
//    static FirmwareManager& GetInstance();
//    int Reload(string& content);
//    int Upgrade(int port, int type, int addr);
//    int UpgradeResult(int status, int &type, list<std::tuple<int, int, int>> &reList);
//
//    tuple<char*, int> GetBegin();
//    tuple<char*, int> GetData(int index);
//    tuple<char*, int> GetFinish();
//    tuple<char*, int> GetActive();
//};
//#endif //XBAT_V3_1_FIRMWAREMANAGER_H
