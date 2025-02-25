#include "Capacity/DcManager.h"
#include <spdlog/spdlog.h>
#include <math.h>
#include <unistd.h>
#include <ConfigGpio.h>


const float I_FACTOR_D = 58.0f;

namespace Xbat {

namespace Capacity {

DcOpError CanDCDC::SwitchRoom(uint8_t v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 1);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;
    SPDLOG_INFO("+++ dc room switch to :{0}", v);

    auto req = can_bus_->QuerySync(0x60 ,0xF0, address, 0x03, 0xAAAA, data, 4);
    std::this_thread::sleep_for(1000ms);       //dcdc need 9s to address
    return DcOpError::OP_SUCCESS;
//for test only ,no need to reply
    // auto rsp = req->Wait(TIMEOUT_100);
    // if(nullptr != rsp){
    //     return DcOpError::OP_SUCCESS;
    // }else{
    //     return DcOpError::OP_RSP_NULL;
    // }
}

CanDCDC::CanDCDC(uint8_t add,uint16_t tp, std::shared_ptr<CanBus> can){
    address = add;
    type = tp;
    can_bus_ = can;
}

DcOpError CanDCDC::QueryVersion(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    uint8_t data[4];
    memset(data, 0, 4);
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x01, VT_VERSION, data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        // can_bus_->RetrySync(req);
        // rsp = req->Wait(TIMEOUT_500);
        // if(nullptr != rsp){
        //     return DcOpError::OP_SUCCESS;
        // }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::CloseIn(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc close in type:{0}  address:{1}", type, address);
    uint8_t data[4];
    memset(data, 0, 4);
    data[1] = 1;
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, VT_SWITCH_IN, data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::CloseOut(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc close out type:{0}  address:{1}", type, address);

    uint8_t data[4];
    memset(data, 0, 4);
    data[1] = 1;
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, VT_SWITCH_OUT, data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::OpenIn(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc open in type:{0}  address:{1}", type, address);
    uint8_t data[4];
    memset(data, 0, 4);
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, VT_SWITCH_IN, data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}
DcOpError CanDCDC::OpenOut(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc open out type:{0}  address:{1}", type, address);
    uint8_t data[4];
    memset(data, 0, 4);
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, VT_SWITCH_OUT, data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}


        // float t = FLOAT_MAX;

        // if(nullptr != rsp){
        //     t = rsp->GetFloat4();
        //     // SPDLOG_INFO("+++ QueryVoltageInCharge value:{0}",t);
        //     item.second->SetVIn(t);

DcOpError CanDCDC::QueryVoltageIn(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc query vol in type:{0}  address:{1}", type, address);
    uint8_t data[4];
    memset(data, 0, 4);
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x01, V_IN_GET,data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        v_in = rsp->GetFloat4();;
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            v_in = rsp->GetFloat4();
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::QueryVoltageOut(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc query vol out type:{0}  address:{1}", type, address);
    uint8_t data[4];
    memset(data, 0, 4);
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x01, V_OUT_GET,data, 4);

    auto rsp = req->Wait(TIMEOUT_1000);
    if(nullptr != rsp){
        v_out = rsp->GetFloat4();;
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_1000);
        if(nullptr != rsp){
            v_out = rsp->GetFloat4();
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::QueryCurrentOut(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc query i out type:{0}  address:{1}", type, address);
    uint8_t data[4];
    memset(data, 0, 4);
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x01, I_OUT_GET,data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        i_out = rsp->GetFloat4();
    // SPDLOG_INFO("+++ dc query i out :{0} ", i_out);

        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            i_out = rsp->GetFloat4();
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}


DcOpError CanDCDC::SetVoltageOut(float v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc set vol out type:{0}  address:{1}", type, address);
    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, V_OUT_SET,data, 4);
    auto rsp = req->Wait(TIMEOUT_500);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_1000);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::SetVoltageOutDefault(float v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc set vol out default type:{0}  address:{1}  msg_type:{2}  v:{3}", type, address, V_OUT_SET_DEFAULT, v);
    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, V_OUT_SET_DEFAULT,data, 4);
    auto rsp = req->Wait(TIMEOUT_1000);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}


// DcOpError CanDCDC::SetCurrentOut(float v, bool isSync){
//     if(nullptr == can_bus_){
//         return DcOpError::OP_BUS_NULL;
//     }
//     // SPDLOG_INFO("+++ dc set i out type:{0}  address:{1}  v:{2}", type, address, v);

//     uint8_t data[4] ={0,0,0,0};
//     memcpy(&data, &v, 4);
//     uint8_t tmp = data[0];
//     data[0] = data[3];
//     data[3] = tmp;
//     tmp = data[1];
//     data[1] = data[2];
//     data[2] = tmp;

//     auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, I_OUT_SET, data, 4);
//     auto rsp = req->Wait(TIMEOUT_1000);
//     if(nullptr != rsp){
//         return DcOpError::OP_SUCCESS;
//     }else{
//         can_bus_->RetrySync(req);
//         rsp = req->Wait(TIMEOUT_1000);
//         if(nullptr != rsp){
//             return DcOpError::OP_SUCCESS;
//         }
//         return DcOpError::OP_RSP_NULL;
//     }
// }

//this fun will be stucked when no rsp
DcOpError CanDCDC::SetCurrentOut(float v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc set i out type:{0}  address:{1}  v:{2}", type, address, v);

    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, I_OUT_SET, data, 4);
    auto rsp = req->Wait(TIMEOUT_2000);

    int tryTimes = 0;
    while (nullptr == rsp && tryTimes < 3){
        SPDLOG_ERROR("dc set i out rsp null and retry, type:{0}  address:{1}  v:{2}", type, address, v);
        tryTimes ++;
        std::this_thread::sleep_for(1000ms);
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_2000);
    }
    if(nullptr == rsp){
        return DcOpError::OP_RSP_NULL;
    }else{
        return DcOpError::OP_SUCCESS;
    }

    // return DcOpError::OP_SUCCESS;
    // if(nullptr != rsp){
    //     return DcOpError::OP_SUCCESS;
    // }else{
    //     SPDLOG_ERROR("dc set i out rsp null sleep 9s and retry, type:{0}  address:{1}  v:{2}", type, address, v);
    //     std::this_thread::sleep_for(9000ms);       //dcdc need 9s to address
    //     SPDLOG_INFO("dc set i out before retry");
    //     can_bus_->RetrySync(req);
    //     rsp = req->Wait(TIMEOUT_2000);
    //     if(nullptr != rsp){
    //         return DcOpError::OP_SUCCESS;
    //     }
    //     return DcOpError::OP_RSP_NULL;
    // }
}


DcOpError CanDCDC::SetCurrentOutDefault(float v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc set i out default type:{0}  address:{1}  v:{2}", type, address, v);
    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, I_OUT_SET_DEFAULT, data, 4);
    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::SetCurrentInDefault(float v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc set i in default type:{0}  address:{1}  msg_type:{2}  v:{3}", type, address, I_IN_SET, v);
    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, I_IN_SET, data, 4);
    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::SetPowerLimitDefault(float v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc set power default type:{0}  address:{1}  v:{2}", type, address, v);
    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, POWER_SET_DEFAULT, data, 4);
    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

DcOpError CanDCDC::SetPowerOffDefault(uint8_t v, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    // SPDLOG_INFO("+++ dc set power off default type:{0}  address:{1}  v:{2}", type, address, v);
    uint8_t data[4] ={0,v,0,0};

    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, POWER_OFF_DEFAULT, data, 4);
    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}


DcOpError CanDCDC::QueryTemp(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc query temp type:{0}  address:{1}", type, address);
    uint8_t data[4] ={0,0,0,0};
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x01, VT_TEMPERATURE,data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        temp = rsp->GetFloat4();;
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            temp = rsp->GetFloat4();;
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}

uint32_t CanDCDC::QueryAlarm(bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }
    uint8_t data[4];
    memset(data, 0, 4);
    // SPDLOG_INFO(" - - - qurey alarm");
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x01, ALARM_GET, data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
            return rsp->GetUint4();;
    }else{
        // can_bus_->RetrySync(req);
        // rsp = req->Wait(TIMEOUT_500);
        // if(nullptr != rsp){
        //     return DcOpError::OP_SUCCESS;
        // }
        return 1111;
    }
}

DcOpError CanDCDC::ResetAlarm(uint16_t alarm_type, bool isSync){
    if(nullptr == can_bus_){
        return DcOpError::OP_BUS_NULL;
    }

    // SPDLOG_INFO("+++ dc close in type:{0}  address:{1}", type, address);
    uint8_t data[4];
    memset(data, 0, 4);
    data[1] = 1;
    auto req = can_bus_->QuerySync(type ,0xF0, address, 0x03, alarm_type, data, 4);

    auto rsp = req->Wait(TIMEOUT_100);
    if(nullptr != rsp){
        return DcOpError::OP_SUCCESS;
    }else{
        can_bus_->RetrySync(req);
        rsp = req->Wait(TIMEOUT_500);
        if(nullptr != rsp){
            return DcOpError::OP_SUCCESS;
        }
        return DcOpError::OP_RSP_NULL;
    }
}


float DcManager::GetChargeVolIn(){
    if( 0 == charge_dcdcs_.size()){
        return FLOAT_MAX;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    auto iter = charge_dcdcs_.begin();
    return iter->second->GetVIn();
}

float DcManager::GetChargeVolOut(){
    if( 0 == charge_dcdcs_.size()){
        return FLOAT_MAX;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    auto iter = charge_dcdcs_.begin();
    return iter->second->GetVOut();
}

float DcManager::GetChargeCurrentOut(){
    if( 0 == charge_dcdcs_.size()){
        return FLOAT_MAX;
    }

    float ret = 0;
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        ret += item.second->GetIOut();
    }
    return ret;
}


float DcManager::GetDischargeVolIn(){
    if( 0 == discharge_dcdcs_.size()){
        return FLOAT_MAX;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    auto iter = discharge_dcdcs_.begin();
    return iter->second->GetVIn();
}

float DcManager::GetDischargeVolOut(){
    if( 0 == discharge_dcdcs_.size()){
        return FLOAT_MAX;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    auto iter = discharge_dcdcs_.begin();
    return iter->second->GetVOut();
}

float DcManager::GetDischargeCurrentOut(){
    if( 0 == discharge_dcdcs_.size()){
        return FLOAT_MAX;
    }

    float ret = 0;
    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        ret += item.second->GetIOut();
    }
    return ret;
}


DcManager &DcManager::GetInstance() {
    static DcManager mng;
    return mng;
}

DcManager::DcManager(){
    DcDetect();
    HeartBeat();
}

DcManager::~DcManager(){
    running_ = false;
    for(auto &item: threads_){
        if(item.joinable()){
            item.join();
        }
    }

    threads_.clear();
    SPDLOG_INFO("DcManager exit success");
}


void DcManager::DcDetect() {
    SPDLOG_INFO("-------------------- start detect");
    thread detThread(&DcManager::StartDetect, this);
    thread loopThread(&DcManager::CalcLoop, this);
    threads_.push_back(std::move( detThread));
    threads_.push_back(std::move( loopThread));

}

void DcManager::StartDetect(){
    // auto socket_can = make_shared<Util::SocketCan>();
    // auto can_open  = socket_can->Open("can0");
    // if(Util::STATUS_OK == can_open){
    //     SPDLOG_INFO("can0 open success");
    // }else{
    //     SPDLOG_ERROR("can0 open failed, return error code:{0}", can_open);
    //     return ;
    // }
    if(0 != access("/proc/net/can",F_OK)){
        SPDLOG_ERROR("/proc/net/can not found, return");
        return ;
    }
    std::string can_name = "can0";
    auto can_bus = std::make_shared<CanBus>(can_name);
    auto rt_open  = can_bus->Open();
    if(Util::STATUS_OK != rt_open){
        return;
    }

    std::this_thread::sleep_for(10000ms);       //dcdc need 9s to address
    for(int add = 0; add < 3; add++){
        for(int j = 0; j < 2;j++){
            std::this_thread::sleep_for(50ms);
            uint16_t type = DC_TYPE[j];
            std::shared_ptr<CanDCDC> dc = std::make_shared<CanDCDC>(add, type, can_bus);
            DcOpError rt = dc->QueryVersion();

            if(DcOpError::OP_SUCCESS == rt){
                if(DC_CHARGE_TYPE == type){
                    std::lock_guard<std::mutex> lk(mtx_chs_);
                    SPDLOG_INFO("charge dcdc, add:{0} type:{1}", add, type);
                    charge_dcdcs_[add] = dc;
                    ch_count_ += 1;
                }else if(DC_DISCHARGE_TYPE == type){
                    std::lock_guard<std::mutex> lk(mtx_dischs_);
                    SPDLOG_INFO("discharge dcdc, add:{0} type:{1}", add, type);
                    discharge_dcdcs_[add] = dc;
                    dc_count_ += 1;
                }
            }else{
                return;
            }
        }
    }
    InitDc();
}

void DcManager::CalcLoop(){
    while(running_){
    float f = FLOAT_MIN;
    float ret  = FLOAT_MIN;
    //query first temp need collect realtime
    // if(false == QueryTemp()){
    //     return ret;
    // }
    // QueryTemp();
    if(0 != charge_dcdcs_.size())
    {
        std::lock_guard<std::mutex> lk(mtx_chs_);
        for(auto &item : charge_dcdcs_){
            f = item.second->GetTemp();
            if(ret < f){
                ret = f;
            }
            uint32_t alm = item.second->QueryAlarm();
            if(0 != (alm & 0x80000000)){
                SPDLOG_ERROR("get charge v_large_alarm  type:{0}  add:{1} ret:{2}", item.second->GetType(), item.second->GetAddr(), ret);
                item.second->ResetAlarm(ALARM_SET);
            }
        }
    }
    if(0 != discharge_dcdcs_.size())
    {
        std::lock_guard<std::mutex> lk(mtx_dischs_);
        for(auto &item : discharge_dcdcs_){
            f = item.second->GetTemp();
            if(ret < f){
                ret = f;
            }
            uint32_t alm = item.second->QueryAlarm();
            if(0 != (alm & 0x80000000)){
                SPDLOG_ERROR("get dis v_large_alarm  type:{0}  add:{1} ret:{2}", item.second->GetType(), item.second->GetAddr(), ret);
                item.second->ResetAlarm(ALARM_SET);
            }
        }
    }
    t_max = ret;
    // SPDLOG_ERROR("------ after calc ttemp:{0}", t_max);
    std::this_thread::sleep_for(2000ms);
    }
}


void DcManager::HeartBeat(){
    thread hbThread(&DcManager::HeartBeatFun, this);
    threads_.push_back(std::move( hbThread));
}
void DcManager::HeartBeatFun(){
    while(running_){
        if(0 == discharge_dcdcs_.size()){
            std::this_thread::sleep_for(2000ms);
            continue;
        }
        {
            std::lock_guard<std::mutex> lk(mtx_chs_);
            for(auto &item : charge_dcdcs_){
                item.second->QueryTemp();
                std::this_thread::sleep_for(1000ms);
            }
        }
        {
            std::lock_guard<std::mutex> lk(mtx_dischs_);
            for(auto &item : discharge_dcdcs_){
                item.second->QueryTemp();
                std::this_thread::sleep_for(1000ms);
            }
        }
    }

}


bool DcManager::CloseChargeIn(bool isSync){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->CloseIn()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::CloseDischargeIn(bool isSync){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->CloseIn()){
            rt = false;
            return rt;
        }
    }
    return rt;
}
bool DcManager::CloseChargeOut(bool isSync){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->CloseOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}
bool DcManager::CloseDischargeOut(bool isSync){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->CloseOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::OpenChargeIn(bool isSync){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->OpenIn()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::OpenDischargeIn(bool isSync){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->OpenIn()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::OpenChargeOut(bool isSync){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->OpenOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::OpenDischargeOut(bool isSync){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->OpenOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

//after query update to dcdc
bool DcManager::QueryVoltageInCharge(){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        auto ret_op = item.second->QueryVoltageIn();
        if(DcOpError::OP_SUCCESS != ret_op){
            SPDLOG_ERROR("QueryVoltageInCharge error ret :{0}", ret_op);
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::QueryVoltageOutCharge(){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->QueryVoltageOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::QueryVoltageInDischarge(){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->QueryVoltageIn()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::QueryVoltageOutDischarge(){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->QueryVoltageOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::QueryDischargeCurrentOut(){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->QueryCurrentOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}



bool DcManager::QueryChargeCurrentOut(){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->QueryCurrentOut()){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::QueryTemp(bool isSync){
    //beat heart quer temp, so no need to query
    return true;
    // bool rt = true;
    // {
    //     std::lock_guard<std::mutex> lk(mtx_chs_);
    //     for(auto &item : charge_dcdcs_){
    //         auto ret_op = item.second->QueryTemp();
    //         if(DcOpError::OP_SUCCESS != ret_op){
    //         SPDLOG_ERROR("QueryTemp ch error ret :{0}", ret_op);
    //             rt = false;
    //             return rt;
    //         }
    //     }
    // }
    // {
    //     std::lock_guard<std::mutex> lk(mtx_dischs_);
    //     for(auto &item : discharge_dcdcs_){
    //         auto ret_op = item.second->QueryTemp();
    //         if(DcOpError::OP_SUCCESS != ret_op){
    //         SPDLOG_ERROR("QueryTemp dis error ret :{0}", ret_op);
    //             rt = false;
    //             return rt;
    //         }
    //     }
    // }

    // return rt;
}

float DcManager::GetMaxTemp(){
    // SPDLOG_ERROR("------ get max temp:{0}", t_max);
    return t_max;
}


bool DcManager::SetChargeVolOut(float v){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetVoltageOut(v)){
            rt = false;
            return rt;
        }
    }
    return rt;
}


bool DcManager::SetChargeVolOutDefault(float v){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetVoltageOutDefault(v)){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::SetDischargeVolOut(float v){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetVoltageOut(v)){
            rt = false;
            return rt;
        }
    }
    return rt;
}


bool DcManager::SetDischargeVolOutDefault(float v){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetVoltageOutDefault(v)){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::SetChargeCurrentOut(float v){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    float vv = v/3000.0f;
    vv = vv * I_FACTOR_D;
    vv = vv / charge_dcdcs_.size();
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetCurrentOut(vv)){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::SetChargeCurrentOutDefault(float v){
    bool rt = true;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }

    float vv = v/3000.0f;
    vv = vv * I_FACTOR_D;
    vv = vv / charge_dcdcs_.size();
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetCurrentOutDefault(vv)){
            rt = false;
            return rt;
        }
    }
    return rt;
}


bool DcManager::SetDischargeCurrentOut(float v){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    float vv = v/3000.0f;
    vv = vv * I_FACTOR_D;
    vv = vv / discharge_dcdcs_.size();
    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetCurrentOut(vv)){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::SetDischargeCurrentOutDefault(float v){
    bool rt = true;
    if( 0 == discharge_dcdcs_.size()){
        return rt;
    }

    float vv = v/3000.0f;
    vv = vv * I_FACTOR_D;
    vv = vv / discharge_dcdcs_.size();
    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        if(DcOpError::OP_SUCCESS != item.second->SetCurrentOutDefault(vv)){
            rt = false;
            return rt;
        }
    }
    return rt;
}

bool DcManager::InitDc(){
    SPDLOG_INFO("---------------------- init dc set default");
    bool rt = false;
    if( 0 == charge_dcdcs_.size()){
        return rt;
    }
    rt = true;

    Config::IoBody do1{"DO1_OUT",0};
    Config::IoBody do2{"DO2_OUT",0};
    vector<Config::IoBody> dos{do1, do2};
    Config::ConfigGpio::GetInstance().Set(dos);

    {
        std::lock_guard<std::mutex> lk(mtx_chs_);
        for(auto &item : charge_dcdcs_){
            item.second->SetPowerOffDefault(0);
            std::this_thread::sleep_for(100ms);
            item.second->SetPowerLimitDefault(1);
            std::this_thread::sleep_for(100ms);
            float i_fac_1 = 1.22 / 3000 / 88;
            item.second->SetCurrentOutDefault(i_fac_1);
            std::this_thread::sleep_for(100ms);
            float i_fac_2 = 30.0f/ 3000 / 88;
            item.second->SetCurrentInDefault(i_fac_2);
            std::this_thread::sleep_for(100ms);
            item.second->SetVoltageOutDefault(53.5);
            std::this_thread::sleep_for(100ms);
            item.second->CloseIn();
            std::this_thread::sleep_for(100ms);
            item.second->CloseOut();
        }
    }
    {
        std::lock_guard<std::mutex> lk(mtx_dischs_);
        for(auto &item : discharge_dcdcs_){
            item.second->SetPowerOffDefault(0);
            std::this_thread::sleep_for(100ms);
            item.second->SetPowerLimitDefault(1);
            std::this_thread::sleep_for(100ms);
            float i_fac_1 = 1.22 / 3000 / 88;
            item.second->SetCurrentOutDefault(i_fac_1);
            std::this_thread::sleep_for(100ms);
            float i_fac_2 = 30.0f/ 3000 / 88;
            item.second->SetCurrentInDefault(i_fac_2);
            std::this_thread::sleep_for(100ms);
            item.second->SetVoltageOutDefault(53.5);
            std::this_thread::sleep_for(100ms);
            item.second->CloseIn();
            std::this_thread::sleep_for(100ms);
            item.second->CloseOut();
        }
    }
    return rt;
}



bool DcManager::SwitchRoom(uint8_t v, bool isSync){
    return true;
    // bool rt = true;
    // if( 0 == charge_dcdcs_.size()){
    //     return rt;
    // }
    // std::lock_guard<std::mutex> lk(mtx_chs_);
    // for(auto &item : charge_dcdcs_){
    //     item.second->SwitchRoom(v);
    //     break;
    //     // if(DcOpError::OP_SUCCESS != item.second->SwitchRoom(v)){
    //     //     rt = false;
    //     //     return rt;
    //     // }
    // }
    // std::this_thread::sleep_for(5000ms);
    // return rt;
}

tuple<int,int> DcManager::GetDcCount(){
    return {ch_count_, dc_count_};
}


}
}

//模块划分
//can 提供reques 接口 及收发包.返回response
//request 和 response分开
//请求业务由dc实现.
//DcManager 不再看到request,只是获取数据,提供获取数据试图,类似group的概念.
//capmgr 负责核容逻辑管理
//日志要很精准
//类型定义单独抽取出来
//抽取概念.