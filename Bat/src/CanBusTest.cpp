#include "CanBusTest.h"
#include <thread>
#include <iostream>
#include <spdlog/spdlog.h>

using namespace std;

CanBusTest &CanBusTest::GetInstance() {
    static CanBusTest mng;
    return mng;
}

CanBusTest::CanBusTest(){

  looper=std::thread([this]{
    this->SendLoop();
  });
}

void CanBusTest::Open(){
      
      
}
CanBusTest::~CanBusTest(){
    SPDLOG_ERROR(" ----ttttt exit----- ");

  if (looper.joinable()){
    running=false;
    looper.join();
  }

}


void CanBusTest::SendLoop() {
    while (running){
    SPDLOG_ERROR(" ----ttttt----- can test high_size:{0}  low_size:{1}", prio_hig_.size(), prio_low_.size());
        std::this_thread::sleep_for(500ms);
  }
}



