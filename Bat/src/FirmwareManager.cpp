#include <FirmwareManager.h>
#include <CRC.h>
#include <fstream>
#include <string.h>
#include <spdlog/spdlog.h>
#include <iostream>

using namespace Xbat::Util;
namespace Xbat {

FirmwareManager::FirmwareManager() {}

FirmwareManager::~FirmwareManager() {}

FirmwareManager &FirmwareManager::GetInstance() {
    static FirmwareManager firm;
    return firm;
}

int FirmwareManager::Reload(string filePath) {
    std::cout<<"filep:"<<filePath<<std::endl;
    port_ = -1;
    addr_ = -1;
    std::lock_guard<std::mutex> guard(mutex_);//加锁进行保护，防止多线程干扰

    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return 1;
    }

    std::streamsize size = file.tellg();
    if (size <= 128 || size > 128 * 1024) {
        return 2;
    }

    file.seekg(0, std::ios::beg);

    //读取文件头并解析参数
    memset(tmpBuffer_, 0, 128);
    auto size_r = file.read(tmpBuffer_, 10).gcount();
    std::cout<<"0::"<<(unsigned char)(tmpBuffer_[0])<<"  1::"<<0xAB<<std::endl;

    if ((unsigned char)(tmpBuffer_[0]) != 0xAB) {
        return 3;
    }

    unsigned short crc = ((unsigned) (tmpBuffer_[1]) << 8) | (unsigned) (tmpBuffer_[2]);
    version_ = ((unsigned) (tmpBuffer_[5]) << 8) | (unsigned) (tmpBuffer_[4]);
    unsigned char *t = (unsigned char *) &version_;
    string vStr = "V" + to_string(t[0]) + "." + to_string(t[1]);
    vStr.insert(2, ".");
//    cout << "version_:" << version_ << " vs:" << vStr << endl;

    fileSize_ = size - 128;//升级文件的前128字节不用传
    file.seekg(128, std::ios::beg);
    file.read(buffer_, fileSize_);
    frameNum_ = fileSize_ / 0xe0;//计算升级包帧数
    if ((fileSize_ % 0xe0) > 0) {
        frameNum_++;
    }

    unsigned short cCrc = CRC::CheckCRC((unsigned char *) buffer_, fileSize_);
    cout<<"crc:"<<crc<<" fc:"<<cCrc<<endl;
    if (crc != cCrc) {
        SPDLOG_ERROR("file crc:{0} Compute crc:{1}", crc, cCrc);
        fileSize_ = 0;
        frameNum_ = 0;
        return 4;
    }
    fileCRC_ = 0;
    for (int i = 0; i < fileSize_; i++) {
        fileCRC_ += buffer_[i];
    }

    return 0;
}


int FirmwareManager::SetUpgradeSensor(int port, int addr) {
    port_ = port;
    addr_ = addr;
    return 0;
}

tuple<int, int> FirmwareManager::GetUpgradeSensor() {
    return {port_, addr_};
}

int FirmwareManager::GetVsersion() {
    return version_;
}

tuple<char *, int> FirmwareManager::GetBegin() {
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

tuple<char *, int> FirmwareManager::GetData(int index) {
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

tuple<char *, int> FirmwareManager::GetFinish() {
    tmpBuffer_[0] = 4;
    tmpBuffer_[1] = 0x03;
    tmpBuffer_[2] = fileType_;
    tmpBuffer_[3] = (fileCRC_ >> 8) & 0xff;  // crc
    tmpBuffer_[4] = (fileCRC_ >> 0) & 0xff;
    return {tmpBuffer_, 5};
}

tuple<char *, int> FirmwareManager::GetActive() {
    tmpBuffer_[0] = 2;
    tmpBuffer_[1] = 0x04;
    tmpBuffer_[2] = fileType_;
    return {tmpBuffer_, 3};
}
}
