#include <Transfer/DCDCManager.h>
#include <spdlog/spdlog.h>
#include <thread>
#include "spdlog/fmt/bin_to_hex.h"
#include "UtilString.h"
#include <Exec.h>
#include <G3000Manager.h>

namespace Xbat {
namespace Transfer {

CanDCDC::CanDCDC(uint8_t add,uint16_t tp){
    address = add;
    type = tp;
}

DCDCManager::DCDCManager() {
    socket_can_ = make_shared<Util::SocketCan>();
    auto can_open  = socket_can_->Open("can0");
    if(Util::STATUS_OK != can_open){
        SPDLOG_ERROR("socket can open failed, return value:{0}", can_open);
        return;
    }
    // thread detThread(&DCDCManager::StartDetect, this);
    // detThread.detach();

    thread sendThread(&DCDCManager::SendLoop, this);
    sendThread.detach();

    thread recvThread(&DCDCManager::RecvLoop, this);
    recvThread.detach();

    thread processThread(&DCDCManager::ProcessRsp, this);
    processThread.detach();

    thread refreshThread(&DCDCManager::CycleRefresh, this);
    refreshThread.detach();
}

DCDCManager::~DCDCManager() {
    if(nullptr != socket_can_){
        socket_can_->Close();
    }
}

DCDCManager &DCDCManager::GetInstance() {
    static DCDCManager mng;
    return mng;
}

            // Util::CanFrameSocket sock_frm;
            // sock_frm.len = req_can_frm->GetData(sock_frm.data);
            // sock_frm.can_id = req_can_frm->GetCanId();
            // Util::CanFrameSocket sock_frm(sock_frm);
            // auto rt_write = socket_can_->Write(sock_frm);

shared_ptr<CanFrame> DCDCManager::GetReq(uint64_t pair_id){
    std::unique_lock<mutex> lk(mtxReqs_);
    if(0!= req_frames_.count(pair_id)){
        return req_frames_[pair_id];
    }else{
        return nullptr;
    }
}

void DCDCManager::RmReq(uint64_t pair_id){
    std::unique_lock<mutex> lk(mtxReqs_);
    req_frames_.erase(pair_id);
}


void DCDCManager::SendLoop() {
    while (true){
        std::shared_ptr<CanFrame> req = nullptr;
        {
            std::lock_guard<std::mutex> lk(mutex_hig);
            // SPDLOG_DEBUG("workloop hig.size:{0}", prio_hig.size());
            if (!prio_hig.empty()) {
                req = prio_hig.front().lock();
                prio_hig.pop();
            }
      }

      if (req == nullptr) {
            std::lock_guard<std::mutex> lk(mutex_low);
            if (!prio_low.empty()) {
                auto req_w = prio_low.front();
                if(! req_w.expired() ) {
                    req = prio_low.front().lock();
                }else{
                    // SPDLOG_DEBUG("workloop get req exp");
                }
                prio_low.pop();
            }
      }

      if(nullptr != req){
        Util::CanFrameSocket sock_frm;
        sock_frm.len = req->GetData(sock_frm.data);
        sock_frm.can_id = req->GetCanId();
        auto rt_write = socket_can_->Write(sock_frm);
        // SPDLOG_INFO("------> send can_id:{0} src:{1} dst:{2} frm_id:{3}",
        //     Util::UtilString::Uint32ToString(sock_frm.can_id),
        //     Util::UtilString::Uint32ToString(req->GetSrcAddr()),
        //     Util::UtilString::Uint32ToString(req->GetDstAddr()),
        //     Util::UtilString::Uint64ToString(req->GetFrameId()));
            auto rsp = req->Wait(TIMEOUT_20);
            if(nullptr != rsp){
                rsp_error_happen = true;
            }
      }
    std::this_thread::sleep_for(5ms);
  }
}


void DCDCManager::RecvLoop(){
    Util::CanFrameSocket sock_frm;
    memset(&sock_frm, 0, sizeof(Util::CanFrameSocket));
    while (true){
        auto rt_read = socket_can_->Read(sock_frm);
        if(Util::STATUS_OK == rt_read){
            auto rsp_can_frm = std::make_shared<CanFrame>(sock_frm.can_id, sock_frm.data, sock_frm.len);
            rsp_frm_que_.enqueue(rsp_can_frm);
            memset(&sock_frm, 0, sizeof(Util::CanFrameSocket));
        }else{
            std::this_thread::sleep_for(5ms);       //dcdc need 9s to address
        }
    }
}

void DCDCManager::ProcessRsp(){
    std::shared_ptr<CanFrame> frm = nullptr;
        while (true){
        frm = nullptr;
        bool has_frm = rsp_frm_que_.try_dequeue(frm);
        if(has_frm && frm){
            //broadcast
            if(false == frm->IsPtp())
            {
                // SPDLOG_INFO("<<<<<:{0}",frm->DumpId());
                //broadcast is pkg between dcdcs, throw them
            }else{
                uint64_t pair_id = frm->GetPairFrameId();
                // SPDLOG_INFO("<------ read:{0}",frm->DumpId());
                auto pair_req = GetReq(pair_id);
                if (nullptr != pair_req){
                    // SPDLOG_INFO("<+++++  find pair request");
                    pair_req->Ack(frm);
                    RmReq(pair_id);
                }
            }
        }
    }
}


void DCDCManager::SaveReq(shared_ptr<CanFrame> req){
    std::unique_lock<mutex> lk(mtxReqs_);
    req_frames_[req->GetFrameId()] = req;
}

void DCDCManager::AddDcdc(uint8_t add, uint16_t type){
    std::shared_ptr<CanDCDC> dc = std::make_shared<CanDCDC>(add, type);
    if(CHARGE_DCDC_TYPE == type){
        std::lock_guard<std::mutex> lk(mtx_chs_);
        SPDLOG_ERROR("charge dcdc, add:{0} type:{1}", add, type);
        charge_dcdcs_[add] = dc;
    }else if(DISCHARGE_DCDC_TYPE == type){
        std::lock_guard<std::mutex> lk(mtx_dischs_);
        SPDLOG_ERROR("discharge dcdc, add:{0} type:{1}", add, type);
        discharge_dcdcs_[add] = dc;
    }
}

std::shared_ptr<CanFrame> DCDCManager::QuerySync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen){
    std::shared_ptr<CanFrame> req = std::make_shared<CanFrame>(dc_type ,s_id, d_id, m_type, v_type,buf, blen);
    SaveReq(req);
    std::unique_lock<std::mutex> lk(mutex_hig);
    prio_hig.push(std::weak_ptr<CanFrame>(req));
    return req;

}
std::shared_ptr<CanFrame> DCDCManager::QueryAsync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen){
    std::shared_ptr<CanFrame> req = std::make_shared<CanFrame>(dc_type ,s_id, d_id, m_type, v_type,buf, blen);
    SaveReq(req);
    std::lock_guard<std::mutex> lk(mutex_low);
    prio_low.push(std::weak_ptr<CanFrame>(req));
    return req;
}

float DCDCManager::MeasureCurrentAi(int gno){
    float f = FLOAT_MAX;
    float in_total = 0;

    char buffer[16];
    int times = 0;

    for (int i = 0; i < 5; i++){
        memset(buffer, 0, 16);
        FILE *pipe = popen("cat /sys/bus/iio/devices/iio:device0/in_voltage0_raw", "r");
        if(nullptr != pipe){
            if(NULL != fgets(buffer, 16, pipe)){
                in_total += std::atof(buffer);
                times +=1;
            }
            pclose(pipe);
        }
        std::this_thread::sleep_for(50ms);       //dcdc need 9s to address
    }

    in_total = in_total / times;
    //采样值
    float v_in = (in_total * 1.8 /4096) / 0.178;
    if(v_in < 0.5){
        v_in = 0.5;
    }
    if(v_in > 4.5){
        v_in = 4.5;
    }
    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr == group){
        return f;
    }
    float range = group->GetGroupInfo().cur_range;
    // float range = 200;
    f = (v_in - 2.5) *(range / 2);
    SPDLOG_INFO("+++ MeasureCurrentAi current_ai:{0}", f);
    current_ai = f;
    return f;
}

void DCDCManager::StartDetect(){
    std::this_thread::sleep_for(10000ms);       //dcdc need 9s to address

    for (int i = 0; i <1; i++){
        for(int add = 0; add < 3; add++){ 
            for(int j = 0; j < 2;j++){
                std::this_thread::sleep_for(50ms);       //dcdc need 9s to address
                uint16_t dc_type = dcdc_type[j];
                uint8_t data[4];
                memset(data, 0, 4);
                // Util::CanFrame cf_to_write(0x0F, add, 0x01, 0x0056,data, 4);
                auto req_can_frm = QuerySync(dc_type ,0xF0, add, 0x01, 0x0056,data, 4);

                // auto req_can_frm = std::make_shared<CanFrame>(dc_type ,0xF0, add, 0x01, 0x0056,data, 4);
                // Util::CanFrameSocket sock_frm;
                // sock_frm.len = req_can_frm->GetData(sock_frm.data);
                // sock_frm.can_id = req_can_frm->GetCanId();
                // auto rt_write = socket_can_->Write(sock_frm);
                // SaveReq(req_can_frm);
                // SPDLOG_INFO("------> send ret:{0}", rt_write);
                // SPDLOG_INFO("------> send can_id:{0} src:{1} dst:{2} frm_id:{3}",
                //     Util::UtilString::Uint32ToString(sock_frm.can_id),
                //     Util::UtilString::Uint32ToString(req_can_frm->GetSrcAddr()),
                //     Util::UtilString::Uint32ToString(req_can_frm->GetDstAddr()),
                //     Util::UtilString::Uint64ToString(req_can_frm->GetFrameId()));
                auto rsp = req_can_frm->Wait(TIMEOUT_50);
                if(nullptr != rsp){
                    AddDcdc(add, dc_type);
                    SPDLOG_INFO("+++ dcdc detect, addr:{0} type:{1}", add, dc_type);
                }else{
                    SPDLOG_ERROR("dcdc detect failed, add:{0} type:{1}", add, dc_type);
                }
        }
        }
    }
}

//todo
std::shared_ptr<CanFrame> DCDCManager::QueryVoltageInCharge(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        uint8_t data[4] ={0,0,0,0};
        if(true == isSync){
            req = QuerySync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, V_IN_GET,data, 4);
        }else{
            req = QueryAsync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, V_IN_GET,data, 4);
        }
        auto rsp = req->Wait(TIMEOUT_100);
        float t = FLOAT_MAX;

        if(nullptr != rsp){
            t = rsp->GetFloat4();
            // SPDLOG_INFO("+++ QueryVoltageInCharge value:{0}",t);
            item.second->SetVIn(t);
        }else{
            SPDLOG_ERROR("get charge in voltage failed! addr:{0} value:{1}", item.first, t);
        }
    }
    return req;
}

std::shared_ptr<CanFrame> DCDCManager::QueryVoltageOutDischarge(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        uint8_t data[4] ={0,0,0,0};
        if(true == isSync){
            req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, V_OUT_GET,data, 4);
        }else{
            req = QueryAsync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, V_OUT_GET,data, 4);
        }
        auto rsp = req->Wait(TIMEOUT_100);
        float t = FLOAT_MAX;

        if(nullptr != rsp){
            t = rsp->GetFloat4();
            SPDLOG_INFO("+++ QueryVoltageOutDischarge addr:{0} value:{1}",item.first, t);
            item.second->SetVIn(t);
        }else{
            SPDLOG_DEBUG("get discharge out voltage failed! addr:{0} value:{1}", item.first, t);
        }
    }
    return req; 
}



// std::shared_ptr<CanFrame> DCDCManager::QueryVoltageOutDischarge(bool isSync){
//     std::shared_ptr<CanFrame> req = nullptr;
//     if( 0 == discharge_dcdcs_.size()){
//         return req;
//     }

//     uint8_t data[4] ={0,0,0,0};
//     std::lock_guard<std::mutex> lk(mtx_dischs_);
//     auto iter = discharge_dcdcs_.begin();
//     if(true == isSync){
//         req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(iter->first), 0x01, 0x0001,data, 4);
//     }else{
//         req =QueryAsync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(iter->first), 0x01, 0x0001,data, 4);
//     }
//     return req;
// }

                // auto rsp = req_can_frm->Wait(TIMEOUT_50);
                // if(nullptr != rsp){
                //     AddDcdc(add, dc_type);
                //     SPDLOG_INFO("dcdc detect success, addr:{0} type:{1}", add, dc_type);

                // }else{
                //     SPDLOG_ERROR("dcdc detect failed, add:{0} type:{1}", add, dc_type);
                // }
//0X0004


std::shared_ptr<CanFrame> DCDCManager::QueryCurrentOutDischarge(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        uint8_t data[4] ={0,0,0,0};
        if(true == isSync){
            req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, I_OUT_GET,data, 4);
        }else{
            req = QueryAsync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, I_OUT_GET,data, 4);
        }
        auto rsp = req->Wait(TIMEOUT_50);
        float t = FLOAT_MIN;
        if(nullptr != rsp){
            t = rsp->GetFloat4();
            item.second->SetIOut(t);
            SPDLOG_INFO("+++ get discharg i, addr:{0} value:{1}", item.first, t);
        }else{
            SPDLOG_INFO("+++ get discharge i, addr:{0} failed", item.first);
        }
    }
    return req;
}


std::shared_ptr<CanFrame> DCDCManager::QueryDischargeTemperature(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        uint8_t data[4] ={0,0,0,0};
        if(true == isSync){
            req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, VT_TEMPERATURE,data, 4);
        }else{
            req = QueryAsync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, VT_TEMPERATURE,data, 4);
        }
        auto rsp = req->Wait(TIMEOUT_50);
        float t = FLOAT_MIN;
        if(nullptr != rsp){
            t = rsp->GetFloat4();
            item.second->SetTemp(t);
            // SPDLOG_INFO("+++ get discharg temp, addr:{0} value:{1}", item.first, t);
        }else{
            SPDLOG_ERROR("+++ get discharge temp, addr:{0} failed", item.first);
        }
    }
    return req;
}
std::shared_ptr<CanFrame> DCDCManager::QueryChargeTemperature(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        uint8_t data[4] ={0,0,0,0};
        if(true == isSync){
            req = QuerySync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, VT_TEMPERATURE,data, 4);
        }else{
            req = QueryAsync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x01, VT_TEMPERATURE,data, 4);
        }
        auto rsp = req->Wait(TIMEOUT_50);
        float t = FLOAT_MIN;

        if(nullptr != rsp){
            t = rsp->GetFloat4();
            item.second->SetTemp(t);
            // SPDLOG_INFO("+++ get charge temp, addr:{0} value:{1}", item.first, t);
        }else{
            SPDLOG_ERROR("+++ get charge temp failed! addr:{0}", item.first);
        }
    }
    return req;
}


std::shared_ptr<CanFrame> DCDCManager::SetVoltageOutDischarge(float v, bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == charge_dcdcs_.size()){
        return req;
    }

    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x03, V_OUT_SET,data, 4);
    }
    SPDLOG_INFO("+++ SetVoltageOutDischarge v:{0}", v);
    //返回最后一个放电模块的请求即可.
    return req;
}

//设置放电模块交流输入上限,多个放电模块,均分电流
std::shared_ptr<CanFrame> DCDCManager::SetCurrentInDischarge(float v_target, bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == charge_dcdcs_.size()){
        return req;
    }
    float v = v_target / discharge_dcdcs_.size();

    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : discharge_dcdcs_){
        req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x03, I_IN_SET,data, 4);
        SPDLOG_INFO("+++ SetCurrentInDischarge addr:{0}  v:{1}", item.first, v);
    }
    return req;
}

//设置充电模块输出电压
std::shared_ptr<CanFrame> DCDCManager::SetVoltageOutCharge(float v, bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == charge_dcdcs_.size()){
        return req;
    }

    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    std::lock_guard<std::mutex> lk(mtx_chs_);
    auto iter = charge_dcdcs_.begin();
    req = QuerySync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(iter->first), 0x03, V_OUT_SET,data, 4);
    SPDLOG_INFO("+++ SetVoltageOutCharge value:{0}", v);

    return req;
}

//设置充电模块输出电流
std::shared_ptr<CanFrame> DCDCManager::SetCurrentOutCharge(float v, bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == charge_dcdcs_.size()){
        return req;
    }

    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 4);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;

    std::lock_guard<std::mutex> lk(mtx_chs_);
    auto iter = charge_dcdcs_.begin();
    req = QuerySync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(iter->first), 0x03, I_OUT_SET,data, 4);
    SPDLOG_INFO("+++ SetCurrentOutCharge value:{0}", v);
    return req;
}

std::shared_ptr<CanFrame> DCDCManager::CloseChargeDCDC(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == charge_dcdcs_.size()){
        return req;
    }
    uint8_t data[4] ={0,1,0,0};
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        req = QuerySync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x03, 0x0030,data, 4);
        SPDLOG_INFO("+++ close charge dcdc add:{0}", item.first);
    }
    return req;
}

std::shared_ptr<CanFrame> DCDCManager::CloseDischargeDCDC(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == discharge_dcdcs_.size()){
        return req;
    }
    uint8_t data[4] ={0,1,0,0};
    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x03, 0x0030,data, 4);
        SPDLOG_INFO("+++ close discharge dcdc add:{0}", item.first);
    }
    return req;
}

std::shared_ptr<CanFrame> DCDCManager::OpenChargeDCDC(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == charge_dcdcs_.size()){
        return req;
    }
    uint8_t data[4] ={0,0,0,0};
    std::lock_guard<std::mutex> lk(mtx_chs_);
    for(auto &item : charge_dcdcs_){
        req = QuerySync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x03, 0x0030, data, 4);
        SPDLOG_INFO("+++ OpenChargeDCDC addr:{0}", item.first);
    }
    return req;
}

std::shared_ptr<CanFrame> DCDCManager::OpenDischargeDCDC(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;
    if( 0 == discharge_dcdcs_.size()){
        return req;
    }
    uint8_t data[4] ={0,0,0,0};
    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        req = QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x03, 0x0030, data, 4);
        SPDLOG_INFO("+++ OpenDischargeDCDC addr:{0}", item.first);
    }
    return req;
}

std::shared_ptr<CanFrame> DCDCManager::fwoQueryAlarmDCDC(bool isSync){
    std::shared_ptr<CanFrame> req = nullptr;

    uint8_t data[4] ={0,0,0,0};
    {
        std::lock_guard<std::mutex> lk(mtx_dischs_);
        for(auto &item : discharge_dcdcs_){
            SPDLOG_INFO("+++ QueryAlarm discharge addr:{0}", item.first);
            req = QueryAsync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x02, 0x0040, data, 4);
            auto rsp = req->Wait(TIMEOUT_50);
            if(nullptr != rsp){
                    // t = rsp->GetFloat4();
                    // item.second->SetTemp(t);
                    // SPDLOG_INFO("get tempetuare, addr:{0} type:{1}", item.first, t);
            }
        }
    }
    {
        std::lock_guard<std::mutex> lk(mtx_chs_);
        for(auto &item : charge_dcdcs_){
            req = QuerySync(CHARGE_DCDC_TYPE ,0xF0,(uint8_t)(item.first), 0x02, 0x0040, data, 4);
            SPDLOG_INFO("+++ QueryAlarm charge addr:{0}", item.first);
        }
    }
    return req;
}

//only for test
void DCDCManager::RoomSwitch(uint8_t v, bool issync){
    uint8_t data[4] ={0,0,0,0};
    memcpy(&data, &v, 1);
    uint8_t tmp = data[0];
    data[0] = data[3];
    data[3] = tmp;
    tmp = data[1];
    data[1] = data[2];
    data[2] = tmp;
    QuerySync(DISCHARGE_DCDC_TYPE ,0xF0,(uint8_t)(0), 0x03, 0xAAAA,data, 4);

    std::this_thread::sleep_for(5000ms);
}


float DCDCManager::GetVoltageInCharge(){
    if( 0 == charge_dcdcs_.size()){
        return FLOAT_MAX;
    }

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    auto iter = charge_dcdcs_.begin();
    return iter->second->GetVIn();
}

float DCDCManager::GetTempMax(){
    float t = FLOAT_MIN;
    {
        std::lock_guard<std::mutex> lk(mtx_chs_);
        for(auto &item : charge_dcdcs_){
            float t_tmp = item.second->GetTemp();
            if(t < t_tmp){
                t =t_tmp;
            }
        }
    }
    {
        std::lock_guard<std::mutex> lk(mtx_dischs_);
        for(auto &item : discharge_dcdcs_){
            float t_tmp = item.second->GetTemp();
            if(t < t_tmp){
                t =t_tmp;
            }
        }
    }
    return t;
}


float DCDCManager::GetIDischarge(){
    float t = FLOAT_MIN;

    std::lock_guard<std::mutex> lk(mtx_dischs_);
    for(auto &item : discharge_dcdcs_){
        float t_tmp = item.second->GetIOut();
        t += t_tmp;
    }
    return t;
}


void DCDCManager::ClearDcdc(int gno){

}

bool DCDCManager::FirstCheck(int gno){
    SPDLOG_INFO("-------------------------------- start first check group:{0}", gno);
    cap_check_info.check_status = CAP_PRE_CHECK;
    cap_check_info.status = CapCheckStatusName[CAP_PRE_CHECK];
    cap_check_info.check_failed = NO_FAILED;
    cap_check_info.check_failed_str = CapCheckFailedName[NO_FAILED];
    cap_check_info.alarm_k1 = "";
    cap_check_info.alarm_d1 = "";

    RoomSwitch(0);
    SPDLOG_INFO("------after switch room");

    auto& gMng = G3000Manager::GetInstance();
    auto [t1, t2, rs] = gMng.GetEnvData();

    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = grp_mgr.GetGroup(gno);
    float current_ai = MeasureCurrentAi(gno);

    if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level,r_max, t_min] = group->GetDataForCapCheck();
        if (fabs( current_ai) > 5 || t_max > ((t2+t1) / 2 + 5) || gv < 43.2){
            SPDLOG_INFO("first check failed gi:{0} t_max:{1} t1:{2} t2:{3} gv:{4}", current_ai, t_max, t1,t2, gv);
            cap_check_info.check_failed = SELF_FAILED;
            cap_check_info.check_failed_str = CapCheckFailedName[SELF_FAILED];
            return false;
        }
        Xbat::Config::GroupInfo g_info = group->GetGroupInfo();
        cap_check_info.v_group = gv;
    }else{
        SPDLOG_INFO("first check failed group null");
        return false;
    }

    //todo 自检判断内阻值是否大于基准值的 1.5
    return true;
}


void DCDCManager::MeasureK1K2(int gno){
    SPDLOG_INFO("-------------------------------- start MeasureK1K2 gno:{0}" ,gno);
    RoomSwitch(1);
    SPDLOG_INFO("--------------after switch room");
    //todo
    auto ResetFun = [&](){
        cap_check_info.check_failed = SELF_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[SELF_FAILED];
        cap_check_info.alarm_k1 = "异常";
    };

    std::this_thread::sleep_for(1000ms);
    group_no = gno;
    cap_check_info.check_status = CAP_PRE_CHECK;
    cap_check_info.status = CapCheckStatusName[CAP_PRE_CHECK];
    cap_check_info.check_failed = NO_FAILED;
    cap_check_info.check_failed_str = CapCheckFailedName[NO_FAILED];
    GetCheckInfo(gno);  //先更新
    time_t tm_start = std::time(nullptr);
    cap_check_info.time_start = tm_start;
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    cap_check_info.k1_status = "闭合";
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    cap_check_info.alarm_k1 = "正常";
    auto req = CloseChargeDCDC();
    if(nullptr == req){
        ResetFun();
        SPDLOG_ERROR("alarm_k1 CloseChargeDCDC req nullptr!!!");
        return;
    }
    auto rsp = req->Wait(TIMEOUT_100);  //D1异常
    if(nullptr == rsp){
        ResetFun();
        SPDLOG_ERROR("alarm_k1 CloseChargeDCDC return nullptr!!!");
        return;
    }
    rsp = nullptr;
    //no discharge dcdc now
    req = CloseDischargeDCDC();
    if(nullptr == req){
        ResetFun();
        SPDLOG_ERROR("alarm_k1 CloseDischargeDCDC req nullptr!!!");
        return;
    }
    rsp = req->Wait(TIMEOUT_100);  //D1异常
    if(nullptr == rsp){
        ResetFun();
        SPDLOG_ERROR("alarm_k1 QueryVoltageInCharge return nullptr!!!");
        return;
    }
    rsp = nullptr;

    req = QueryVoltageInCharge();
    if(nullptr == req){
        SPDLOG_ERROR("alarm_k1 QueryVoltageInCharge req nullptr!!!");
        ResetFun();
        return;
    }
    cap_check_info.v_bus = GetVoltageInCharge();

    rsp = req->Wait(TIMEOUT_100);  //D1异常
    if(nullptr == rsp){
        SPDLOG_ERROR("alarm_k1 QueryVoltageInCharge return nullptr!!!");
        ResetFun();
        return;
    }
    float current_ai = MeasureCurrentAi(gno);
    cap_check_info.i_k1 = current_ai;
    cap_check_info.i_group = current_ai;

  GroupManager& grp_mgr = GroupManager::GetInstance();
  auto group = grp_mgr.GetGroup(gno);

  if (nullptr != group ){
    auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
    SPDLOG_ERROR("++++++++++++ std_cap:{0}  i_g:{1}  v_g:{2}  cap_info_v:{3}", std_cap, gi, gv, cap_check_info.v_group);
    cap_check_info.r_k1 = fabs((cap_check_info.v_bus - cap_check_info.v_group ) / current_ai);
    if(fabs(cap_check_info.v_bus - cap_check_info.v_group) > 1.0f){
        SPDLOG_ERROR("alarm_k1 error v_bus:{0}, v_group:{1}", cap_check_info.v_bus, cap_check_info.v_group);
        ResetFun();
    }
  }else{
    SPDLOG_ERROR("alarm_k1 error group null");
    ResetFun();
  }
}

void DCDCManager::MeasureD1(int gno){
    if( NO_FAILED != cap_check_info.check_failed ){
        return;
    }
    RoomSwitch(2);
    std::this_thread::sleep_for(1000ms);
    auto ResetFun = [&](){
        CloseChargeDCDC();    //todo //DC检测失败,也要关
        Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
        std::this_thread::sleep_for(5ms);
        Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);             //K1闭合
        cap_check_info.k1_status = "闭合";
        SPDLOG_INFO("+++ set DO1_OUT to 0");
        std::this_thread::sleep_for(5ms);
        Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
        cap_check_info.check_failed = SELF_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[SELF_FAILED];
    };

    SPDLOG_INFO("-------------------------------- start MeasureD1 gno:{}",gno);
    //更新分组信息
    GetCheckInfo(gno);
    std::this_thread::sleep_for(1000ms);
    time_t tm_start = std::time(nullptr);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);             //K1断开
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);             //充电电路接通
    cap_check_info.k1_status = "断开";
    SPDLOG_INFO("+++ set DO1_OUT to 1");
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    // Config::ConfigGpio::GetInstance().OUT("DO2_IN", 0);             //准备充电
    //query voltage in charge just for test only
    auto req1 = QueryVoltageInCharge();
    if(nullptr == req1){
        SPDLOG_ERROR("QueryVoltageInCharge return nullptr!!!");
        return;
    }
    auto rsp1 = req1->Wait(TIMEOUT_50);  //D1异常
    if(nullptr == rsp1){
        return;
    }

    auto req = SetVoltageOutCharge(GetVoltageInCharge() + debug_param.v_step * 2);
    if(nullptr == req){
        cap_check_info.alarm_d1 = "异常";
        SPDLOG_ERROR("SetVoltageOutCharge return nullptr!!!");
        ResetFun();
        return;
    }
    auto rsp = req->Wait(TIMEOUT_50);  //D1异常
    if(nullptr == rsp){
        cap_check_info.alarm_d1 = "异常";
        ResetFun();
        return;
    }

    rsp = nullptr;
    req = SetCurrentOutCharge(debug_param.i_target);
    if(nullptr == req){
        cap_check_info.alarm_d1 = "异常";
        SPDLOG_ERROR("SetCurrentOutCharge return nullptr!!!");
        ResetFun();
        return;
    }
    rsp = req->Wait(TIMEOUT_50);  //D1异常
    if(nullptr == rsp){
        cap_check_info.alarm_d1 = "异常";
        ResetFun();
        return;
    }
    rsp = nullptr;

    req = OpenChargeDCDC();
    if(nullptr == req){
        cap_check_info.alarm_d1 = "异常";
        SPDLOG_ERROR("OpenChargeDCDC return nullptr!!!");
        ResetFun();
        return;
    }
    rsp = req->Wait(TIMEOUT_50);  //D1异常
    if(nullptr == rsp){
        cap_check_info.alarm_d1 = "异常";
        ResetFun();
        return;
    }

    while(true){
        float current_ai = MeasureCurrentAi(gno);
        float current_diff = fabs(current_ai) - debug_param.i_target ;
        cap_check_info.i_d1 = -current_diff;
        cap_check_info.v_d1 = cap_check_info.v_group - GetVoltageInCharge();
        SPDLOG_INFO("++++++ current_ai:{0} current_diff:{1}  v_d:{2}", current_ai, current_diff, cap_check_info.v_d1);
        //+- 0.5的误差
        if(fabs(current_diff) > 0.5){
            float nxt_current = debug_param.i_target - 2 * current_diff;
            SPDLOG_INFO("++++++ nxt_current:{0}", nxt_current);
            req = SetCurrentOutCharge(nxt_current);
            if(nullptr == req){
                SPDLOG_ERROR("SetCurrentOutCharge return nullptr!!!");
                ResetFun();
                return;
            }
            rsp = req->Wait(TIMEOUT_50);  //D1异常
            if(nullptr == rsp){
                ResetFun();
                return;
            }
            rsp = nullptr;
            std::this_thread::sleep_for(1000ms);
            time_t tm_end = std::time(nullptr);
            if(tm_end - tm_start > 20){
                cap_check_info.alarm_d1 = "异常";
                SPDLOG_ERROR("time out occour!!!");
                ResetFun();
                break;
            }
        }else{
            if(fabs(cap_check_info.v_d1) > 0.9f){
                    cap_check_info.alarm_d1 = "异常";   //异常
            }else{
                cap_check_info.alarm_d1 = "正常";
            }
            break;
        }
    }
    if(nullptr == req){
        cap_check_info.alarm_d1 = "异常";
        SPDLOG_ERROR("CloseChargeDCDC return nullptr!!!");
        ResetFun();
        return;
    }
    rsp = req->Wait(TIMEOUT_50);
    if(nullptr == rsp){
        cap_check_info.alarm_d1 = "异常";
        ResetFun();
        return;
    }
}

void DCDCManager::DischargeFront(int gno){
    if( NO_FAILED != cap_check_info.check_failed ){
        return;
    }
    RoomSwitch(3);
    auto ResetFun = [&](){
        Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
        std::this_thread::sleep_for(5ms);
        Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
        std::this_thread::sleep_for(100ms);
        Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);
        cap_check_info.k1_status = "闭合";
        SPDLOG_INFO("+++ set DO1_OUT to 0");
        SPDLOG_INFO("+++ set DO2_OUT to 0");
        std::this_thread::sleep_for(5ms);
        Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
        OpenDischargeDCDC();    //异常关闭
    };

    SPDLOG_INFO("-------------------------------- start DischargeFront gno:{0}", gno);
    std::this_thread::sleep_for(1000ms);

    alarm_front_dis = "";
    time_t tm_start = std::time(nullptr);
    time_t tm_stop = tm_start;
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);
    cap_check_info.k1_status = "断开";
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 1);
    SPDLOG_INFO("+++ set DO1_OUT to 1");
    SPDLOG_INFO("+++ set DO2_OUT to 1");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    //dcdc已在MeasureK1K2 关
    //先手动获取母线电压,后续用DO()函数不间断获取母线电压
    auto req1 = QueryVoltageInCharge();
    if(nullptr == req1){
        SPDLOG_ERROR("QueryVoltageInCharge return nullptr!!!");
        return;
    }
    auto rsp1 = req1->Wait(TIMEOUT_50);  //D1异常
    if(nullptr == rsp1){
        return;
    }
    //放电输出v_bus+1
    auto req = SetVoltageOutDischarge(GetVoltageInCharge() + debug_param.v_step);
    if(nullptr == req){
        cap_check_info.check_failed = FRONT_DIS_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[FRONT_DIS_FAILED];
        SPDLOG_ERROR("SetVoltageOutDischarge return nullptr!!!");
        return;
    }
    auto rsp = req->Wait(TIMEOUT_50);
    if(nullptr == rsp){
        cap_check_info.check_failed = FRONT_DIS_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[FRONT_DIS_FAILED];
        return;
    }
    //设置蓄电池输入电流为60A,60可通过web配置
    req = SetCurrentInDischarge( debug_param.i_target);
    if(nullptr == req){
        SPDLOG_ERROR("SetCurrentInDischarge return nullptr!!!");
        cap_check_info.check_failed = FRONT_DIS_FAILED;
        return;
    }
    rsp = req->Wait(TIMEOUT_50);
    if(nullptr == rsp){
        cap_check_info.check_failed = FRONT_DIS_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[FRONT_DIS_FAILED];
        return;
    }

    req = OpenDischargeDCDC();
    if(nullptr == req){
        cap_check_info.check_failed = FRONT_DIS_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[FRONT_DIS_FAILED];
        ResetFun();
        SPDLOG_ERROR("OpenDischargeDCDC return nullptr!!!");
        return;
    }
    rsp = req->Wait(TIMEOUT_50);  //D1异常
    if(nullptr == rsp){
        ResetFun();
        cap_check_info.check_failed = FRONT_DIS_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[FRONT_DIS_FAILED];
        return;
    }
    //将电流恒定在60A, 预放电要放足30s
    while((tm_stop - tm_start) < 30){
        float current_ai = MeasureCurrentAi(gno);
        float current_diff = current_ai - debug_param.i_target;
        //+- 0.5的误差
        if(fabs(current_diff) > 0.5){
            float nxt_current = current_ai - current_diff;
            req = SetCurrentInDischarge(nxt_current);
            if(nullptr == req){
                cap_check_info.check_failed = FRONT_DIS_FAILED;
                cap_check_info.check_failed_str = CapCheckFailedName[FRONT_DIS_FAILED];
                ResetFun();
                SPDLOG_ERROR("SetCurrentOutCharge req nullptr!!!");
                return;
            }
            rsp = req->Wait(TIMEOUT_50);  //D1异常
            if(nullptr == rsp){
                cap_check_info.check_failed = FRONT_DIS_FAILED;
                cap_check_info.check_failed_str = CapCheckFailedName[FRONT_DIS_FAILED];
                ResetFun();
                return;
            }
            rsp = nullptr;
        }
        std::this_thread::sleep_for(100ms);
        tm_stop = std::time(nullptr);
    }
}

void DCDCManager::DischargeFormal(int gno){
    if( NO_FAILED != cap_check_info.check_failed ){
        return;
    }
    RoomSwitch(4);
    auto FailedFun = [&](){
        cap_check_info.check_status = CHARGE_WAIT;
        cap_check_info.status = CapCheckStatusName[CHARGE_WAIT];
        cap_check_info.check_failed = DIS_FAILED;
        cap_check_info.check_failed_str = CapCheckFailedName[DIS_FAILED];
        OpenDischargeDCDC();
        //放电异常关闭后,怎么处理开关
        Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
        std::this_thread::sleep_for(5ms);
        Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);
        cap_check_info.k1_status = "断开";
        std::this_thread::sleep_for(10ms);
        Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 1);
        SPDLOG_INFO("+++ set DO1_OUT to 1");
        SPDLOG_INFO("+++ set DO2_OUT to 1");
        std::this_thread::sleep_for(5ms);
        Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);      
    };

    if(NO_FAILED!= cap_check_info.check_failed ){
        return;
    }
    std::this_thread::sleep_for(1000ms);
    SPDLOG_INFO("-------------------------------- start DischargeFormal gno:{0}", gno);
    int64_t tm_start = std::time(NULL);
    int64_t tm_end = tm_start;
    cap_check_info.time_start = tm_start;
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);
    cap_check_info.k1_status = "断开";
    std::this_thread::sleep_for(10ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    cap_check_info.check_status = CAP_DISCHARGE;
    cap_check_info.status = CapCheckStatusName[CAP_DISCHARGE];
//    volume_dis = 
    //升压1v
    auto req = SetVoltageOutDischarge(GetVoltageInCharge() + 2 * debug_param.v_step);
    if(nullptr == req){
        FailedFun();
        SPDLOG_ERROR("SetVoltageOutDischarge return nullptr!!!");
        return;
    }
    auto rsp = req->Wait(TIMEOUT_50);
    if(nullptr == rsp){
        FailedFun();
        return;
    }
    float i_input = check_param[group_no].i_discharge;
    //设置蓄电池输入电流为60A,60可通过web配置
    req = SetCurrentInDischarge(i_input);  //todo 用户设置的放电电流
    if(nullptr == req){
        SPDLOG_ERROR("SetCurrentInDischarge return nullptr!!!");
        FailedFun();
        return;
    }
    rsp = req->Wait(TIMEOUT_50);  //D1异常
    if(nullptr == rsp){
        FailedFun();
        return;
    }
    // 开始计算放电容量. 并送出已放容量.
    //将电压恒定在60A
    while(true){
        float current_ai = MeasureCurrentAi(gno);
        float current_diff = current_ai - i_input;
        float vol_dis = (tm_end - tm_start) * fabs( current_ai);
        cap_check_info.volume_dis = (cap_check_info.volume_dis  + vol_dis); 
        //+- 0.5的误差
        if(fabs(current_diff) > 0.5){
            float nxt_current = current_ai - current_diff;
            req = SetCurrentInDischarge(nxt_current);
            if(nullptr == req){
                FailedFun();
                SPDLOG_ERROR("SetCurrentOutCharge req nullptr!!!");
                return;
            }
            rsp = req->Wait(TIMEOUT_50);  //D1异常
            if(nullptr == rsp){
                FailedFun();
                return;
            }
            rsp = nullptr;
            std::this_thread::sleep_for(5000ms);
        }
    }
}

void DCDCManager::MeasureDcdcAlarm(int gno){

}

void DCDCManager::DischargeStop(int gno){
    //升压1v
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    Config::ConfigGpio::GetInstance().OUT("DO2_IN", 0);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    auto req = CloseDischargeDCDC();
    if(nullptr == req){
        SPDLOG_ERROR("CloseDischargeDCDC request nullptr!!!");
        return;
    }
    auto rsp = req->Wait(TIMEOUT_50);
    if(nullptr == rsp){
        SPDLOG_ERROR("CloseDischargeDCDC response nullptr!!!");
        return;
    }
}

string DCDCManager::GetAlarmD1(int gno){
    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr == group){
        // d1_alarm = "告警";
        return d1_alarm;
    }
    auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
    float v_bus = GetVoltageInCharge();
    if(!d1_alarm.empty()){
        if( FLOAT_MAX != v_bus && fabs(v_bus - gv) < 0.9f){
            d1_alarm = "正常";
        }
            d1_alarm = "告警";
    }
    return d1_alarm;
}

string DCDCManager::GetAlarmK1(int gno){
    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr == group){
        // k1_alarm = "告警";
        return k1_alarm;
    }
    auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
    float v_bus = GetVoltageInCharge();
    if(!k1_alarm.empty()){
        if( FLOAT_MAX != v_bus && fabs(v_bus - gv) < 0.005f){
            k1_alarm = "正常";
        }
            k1_alarm = "告警";
    }
    return k1_alarm;
}

string DCDCManager::GetAlarmFrontDischarge(int gno){
    return alarm_front_dis;
}

int DCDCManager::CanDetect() {
    SPDLOG_INFO("-------------------------------- start detect");
    auto can_open  = socket_can_->Open("can0");
    if(Util::STATUS_OK == can_open){
        SPDLOG_INFO("can0 open success");
    }else{
        SPDLOG_ERROR("can0 open failed, return error code:{0}", can_open);
        return (int)can_open;
    }

    thread detThread(&DCDCManager::StartDetect, this);
    detThread.detach();
}

void DCDCManager::ResetCheckInfo(int gno){
    d1_alarm = "";
    k1_alarm = "";
}

void DCDCManager::CycleRefresh(){
    while(true)
    {
        QueryChargeTemperature(false);
        QueryDischargeTemperature(false);
        MeasureCurrentAi(group_no);
        QueryVoltageInCharge(false);
        cap_check_info.temp_inner = GetTempMax();
        StatusCheck();
        QueryCurrentOutDischarge(false);
        std::this_thread::sleep_for(1000ms);
    }
}

void DCDCManager::StatusCheck(){
    static int64_t tm_last = std::time(NULL);
    switch(cap_check_info.check_status){
        case CAP_PRE_CHECK:
            break;
        case CAP_DISCHARGE:
        {
            cap_check_info.time_stop = std::time(nullptr);
            auto group = GroupManager::GetInstance().GetGroup(group_no);
            if(nullptr == group){
            SPDLOG_ERROR("group get nullptr!!!");
            break;
            }

            CheckParam pm = check_param[group_no];

            if(cap_check_info.time_stop - cap_check_info.time_start >= pm.time_discharge * 3600){
                cap_check_info.check_status = Transfer::CapCheckStatus::CHARGE_WAIT;
                cap_check_info.status = CapCheckStatusName[CHARGE_WAIT];
            }

            //设备运行异常停止
            auto[cap_std, ig, vg, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
            if((v_level - v_min > 0.5) ||
                (t_max - t_level > 5) ||
                (GetTempMax() > 85)  ||
                (ig < pm.i_discharge)   //负载不满足核容要求
            ){
                cap_check_info.check_status = Transfer::CapCheckStatus::CHARGE_WAIT;
                cap_check_info.status = CapCheckStatusName[CHARGE_WAIT];
                cap_check_info.check_failed = BAT_WEAK;
                cap_check_info.check_failed_str = CapCheckFailedName[BAT_WEAK];
                SPDLOG_INFO("stats change from discharge to charge_wait because Bat self");
                SPDLOG_INFO("v_level:{0} v_min:{1} t_level:{2}  t_max:{3} i_group:{4}  i_dis:{5}",
                v_level, v_min, t_level, t_max,ig, pm.i_discharge);
            }

            //设置阈值判断, //todo已放电容量.
            if((vg < pm.v_group_thr) ||
                (v_min < pm.v_bat_thr) ||
                (t_max > pm.t_bat_thr) ||
                (cap_check_info.volume_dis > pm.vol_discharge * 3600) ||
                (GetVoltageInCharge() < pm.v_group_thr) //母线电压异常终止
            ){
                cap_check_info.check_status = Transfer::CapCheckStatus::CHARGE_WAIT;
                cap_check_info.status = CapCheckStatusName[CHARGE_WAIT];
                cap_check_info.check_failed = V_THRES_TOUCH;
                cap_check_info.check_failed_str = CapCheckFailedName[V_THRES_TOUCH];
                SPDLOG_INFO("stats change from discharge to charge_wait because threshold ");
                SPDLOG_INFO("v_group:{0} v_bus:{1} thrd:{2}  v_bat_min:{3} thrd:{4}  v_bat_max:{5} thrd:{6}",
                vg, GetVoltageInCharge(), pm.v_group_thr, v_min,pm.v_bat_thr, t_max, pm.t_bat_thr);
            }

            //连续10s,停止核容 //todo
            int64_t tm_now = time(NULL);
            if(current_ai < pm.i_discharge * 0.98 && tm_now - tm_last > 10) 
            {
                cap_check_info.check_status = Transfer::CapCheckStatus::CHARGE_WAIT;
                cap_check_info.status = CapCheckStatusName[CHARGE_WAIT];
                cap_check_info.check_failed = CAP_I_WEAK;
                cap_check_info.check_failed_str = CapCheckFailedName[CAP_I_WEAK];
                SPDLOG_INFO("stats change from discharge to charge_wait because ai < 0.98i_t");
                SPDLOG_INFO("current_ai:{0} pm.i_discharge:{1} ",  current_ai, pm.i_discharge);
            }else{
                tm_last = tm_now;
            }
            //I2 放电某快输出电流
            //I3 = ig;
            // if(fabs(I3 - I2) <= 2.0)    //认为市电掉电 //需要ig与初始放电时的ig比较,如果变化大于2A
            // GetVoltageInCharge() 
            //13 todo 检测2s后停止.
            auto& gMng = G3000Manager::GetInstance();
            auto [t1, t2, rs] = gMng.GetEnvData();
            if(t1 > 45 || t2 > 45){
                cap_check_info.check_status = Transfer::CapCheckStatus::CHARGE_WAIT;
                SPDLOG_INFO("stats change from discharge to charge_wait because temperature");
            }
            // if(fabs(GetIDischarge() - current_ai) > 1){
            //     cap_check_info.check_status = Transfer::CapCheckStatus::CHARGE_WAIT;
            //     SPDLOG_INFO("stats change from discharge to charge_wait because temperature");
            // }
        }
            break;
        case CHARGE_WAIT:
            DischargeStop(group_no);        //无外界输入,只能自停
            cap_check_info.check_status = CHARGE_WAIT;
            cap_check_info.status = CapCheckStatusName[CHARGE_WAIT];
        default:
            std::this_thread::sleep_for(500ms);
            break;
    }
}


void DCDCManager::SetDebugParam( const DebugParam &param){
    memcpy(&debug_param, &param, sizeof(DebugParam));
    SPDLOG_INFO("set debug param i_target:{0}  v_step:{1}", param.i_target,param.v_step);
}

int DCDCManager::SetParam(const CheckParam& param){
        if(0 == param.group){
            memcpy(&(check_param[0]),&param,sizeof(CheckParam));
            return 0;
        }else if(1 == param.group){
            memcpy(&(check_param[1]),&param,sizeof(CheckParam));
            return 0;
        }else{
            return -1;
        }

    }
CheckParam DCDCManager::GetParam(int gno){
  if(0 == gno){
    return check_param[0];
  }else if(1 == gno){
    return check_param[1];
  }else{
    CheckParam pm;
    return pm;
  }
}

CapCheckInfo DCDCManager::GetCheckInfo(int gno){
    cap_check_info.group = gno;

    cap_check_info.v_bus = GetVoltageInCharge();
    cap_check_info.temp_inner = GetTempMax();

    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = grp_mgr.GetGroup(gno);
    if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
        cap_check_info.v_group = gv;
        cap_check_info.i_load = gi;
        cap_check_info.volume = std_cap;
        cap_check_info.v_bat_min = v_min;
        cap_check_info.t_bat_max = t_max;
    }
    return cap_check_info;
}


bool DCDCManager::HasDcdcDev(){
    if(0 == charge_dcdcs_.size() && 0 == discharge_dcdcs_.size()) {
        return false;
    }
    return true;
};

// target_stable_i
void DCDCManager::StableI(){
//
}


}
}
