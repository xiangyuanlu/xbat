//
// Created by chenjiachuan on 2019/6/21.
//

#include "log.h"

#include "gtest/gtest.h"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <glog/logging.h>
#include <atomic>
#include <chrono>

using namespace xbrother;
using namespace std;
/*
TEST(log,LogInfoLogSizeContinTest){
    atomic_uint appendLogSize(0);
    //默认为50000条
    while(true){
        this_thread::sleep_for(chrono::seconds(1));
        uint maxLogSize = 10;
        if(appendLogSize.compare_exchange_strong(maxLogSize,0)){
            std::cout<<"aaaaa:"<<appendLogSize<<std::endl;
            return;
        }
        std::cout<<"bbbb:"<<appendLogSize<<" maxLogSize:"<<maxLogSize<<std::endl;
        appendLogSize++;
    }
}
//测试文件个数清理
TEST(log,LogInfoNumClearTest){
    log::getLog().installLog("/tmp/tmp.Kj85Or3szT/cmake-build-debug/log");
    log::getLog().clearLog();
}

TEST(log,LogInfoTest){
    log::getLog().installLog();
    Debugf("test debuf fail");
    Infof("hello word %d",5);
    Infof("hello word %d",5);
    while(true){
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        Infof("hello word %d",5);
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

//测试文件个数清理
TEST(log,LogInfoNumClearTest){
    log::getLog().installLog("/tmp/tmp.Njv1NkwgUQ/cmake-build-debug/lib/log");
    log::getLog().clearLog();
}
int main(int argc, char **argv){
    google::InitGoogleLogging(argv[0]);
    ::testing::InitGoogleTest(&argc,argv);
    return  RUN_ALL_TESTS();
}
*/
