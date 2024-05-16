#include <CheckCapacity.h>
#include <spdlog/spdlog.h>
#include <Transfer/DCDCManager.h>

#include <iostream>
#include <thread>

using namespace Xbat::Config;
namespace Xbat {

CheckCapacity::CheckCapacity() {

}

CheckCapacity::~CheckCapacity() {}

CheckCapacity &CheckCapacity::GetInstance() {
  static CheckCapacity mng;
  return mng;
}

int CheckCapacity::DevCheck(){
  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  auto ret_dect = dcdc_mgr.CanDetect();
  return ret_dect;
}


int CheckCapacity::PreCheck(std::shared_ptr<CheckParam> param){
  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  return 0;
}


}  // namespace Xbat
