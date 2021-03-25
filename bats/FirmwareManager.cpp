//
// Created by wuzhixi on 2021/3/9.
//

#include "FirmwareManager.h"
#include "xbus/xbus_port.h"
#include "bat_manager.h"
#include "../common/crc.h"
#include <fstream>

using namespace std;

FirmwareManager::FirmwareManager() {}
FirmwareManager::~FirmwareManager() {}
FirmwareManager& FirmwareManager::GetInstance() {
    static FirmwareManager firm;
    return firm;
}

int FirmwareManager::Reload(string& content) {
    std::lock_guard<std::mutex> guard(mutex_);//加锁进行保护，防止多线程干扰
    if (content.size() > 128 * 1024) {
        return 1;
    }

    //读取文件头并解析参数
    memcpy(tmpBuffer_, content.c_str(), 10);
    if (tmpBuffer_[0] != 0xAB) {//|| tmpBuffer_[8] != 0x01
        return 2;
    }

    int crc = ((unsigned)(tmpBuffer_[1]) << 8) | (unsigned)(tmpBuffer_[2]);
    version_ = ((unsigned)(tmpBuffer_[5]) << 8) | (unsigned)(tmpBuffer_[4]);
    unsigned char* t = (unsigned char*)&version_;
    string vStr = "V" + to_string(t[0]) + "." + to_string(t[1]);
    vStr.insert(2, ".");
    cout<<"version_:"<<version_<<" vs:"<<vStr<<endl;

    fileSize_ = content.size() - 128;//升级文件的前128字节不用传
    memcpy(buffer_, content.c_str()+128, fileSize_);
    frameNum_ = fileSize_ / 0xe0;//计算升级包帧数
    if ((fileSize_ % 0xe0) > 0) {
        frameNum_++;
    }

    if (crc != CheckCRC((unsigned char *) buffer_, fileSize_)) {
        fileSize_ = 0;
        frameNum_ = 0;
        return 3;
    }
    fileCRC_ = 0;
    for (int i = 0; i < fileSize_; i++) {
        fileCRC_ += buffer_[i];
    }

    return 0;
}


int FirmwareManager::Upgrade(int port, int type, int addr) {
    std::lock_guard<std::mutex> guard(mutex_);//加锁进行保护，防止多线程干扰
    if (fileSize_ == 0) {
        return 1;
    }
    port_ = port;
    addr_ = addr;
    type_ = type;
    XBusPort *xbusPort = XBusPort::Inst(port);
    if (xbusPort == nullptr) {
        return 2;
    }

    resultList_.clear();
    int rc = xbusPort->UpgradeMode(addr, type);
    if (rc != 0) {
        return rc;
    }

    return 0;
}

int FirmwareManager::UpgradeResult(int status, int &type, list<std::tuple<int, int, int>> &reList) {
    XBusPort *xbusPort = XBusPort::Inst(port_);
    if (xbusPort == nullptr) {
        return 1;
    }
    type = type_;
    if (resultList_.empty()) {
        if (addr_ == 0) {
            int index = 0;
            while (true) {
                index++;
                int version = xbusPort->MeasureVersion(index, type_);
                if (version == -1) {
                    break;
                }

                if (version == version_) {
                    resultList_.push_back({index, version, 1});
                } else {
                    resultList_.push_back({index, version, 0});
                }
            }
        } else if (addr_ > 0) {
            int version = xbusPort->MeasureVersion(addr_, type_);
            if (version == version_) {
                resultList_.push_back({addr_, version, 1});
            } else {
                resultList_.push_back({addr_, version, 0});
            }
        } else {
            return 2;
        }
    }

    for (auto &iter : resultList_) {
        if ((status == 1 && std::get<2>(iter) == 1) || (status == 2 && std::get<2>(iter) == 0)) {
            continue;
        }
        reList.push_back(iter);
    }

    return 0;
}

tuple<char*, int> FirmwareManager::GetBegin() {
    tmpBuffer_[0] = 7;
    tmpBuffer_[1] = 0x01;
    tmpBuffer_[2] = fileType_;
    tmpBuffer_[3] = (fileSize_ >> 24) & 0xff;
    tmpBuffer_[4] = (fileSize_ >> 16) & 0xff;
    tmpBuffer_[5] = (fileSize_ >> 8) & 0xff;
    tmpBuffer_[6] = (fileSize_ >> 0) & 0xff;
    tmpBuffer_[7] = 0xe0;
    return {tmpBuffer_, 8};
}

tuple<char*, int> FirmwareManager::GetData(int index) {
    if (index >= frameNum_) {
        return {nullptr, 0};
    }
    int fz = 0xe0;
    if (0xe0 * (index + 1) > fileSize_) {
        fz = fileSize_ - (0xe0 * index);
    }
    tmpBuffer_[0] = 5 + fz;
    tmpBuffer_[1] = 0x02;
    tmpBuffer_[2] = fileType_;
    tmpBuffer_[3] = (index >> 8) & 0xff;
    tmpBuffer_[4] = (index >> 0) & 0xff;
    tmpBuffer_[5] = fz;

    for (int i = 0; i < fz; i++) {
        tmpBuffer_[6 + i] = buffer_[index * 0xe0 + i];
    }
    return {tmpBuffer_, 6 + fz};
}

tuple<char*, int> FirmwareManager::GetFinish() {
    tmpBuffer_[0] = 4;
    tmpBuffer_[1] = 0x03;
    tmpBuffer_[2] = fileType_;
    tmpBuffer_[3] = (fileCRC_ >> 8) & 0xff;  // crc
    tmpBuffer_[4] = (fileCRC_ >> 0) & 0xff;
    return {tmpBuffer_, 5};
}

tuple<char*, int> FirmwareManager::GetActive() {
    tmpBuffer_[0] = 2;
    tmpBuffer_[1] = 0x04;
    tmpBuffer_[2] = fileType_;
    return {tmpBuffer_, 3};
}

