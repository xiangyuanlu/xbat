#include <mqtt/mqttClient.h>
#include <UsbKey/ECCVerify.h>
#include "Protobuf/XLink.pb.h"
#include <spdlog/spdlog.h>
#include <UtilString.h>
#include <Network.h>
#include <GroupManager.h>
#include <G3000Manager.h>
#include <unistd.h>
#include <fcntl.h>
#include "Capacity/CapacityCheck.h"
#include <Exec.h>
#include <iostream>
#include <fstream>
#include <UtilFile.h>

namespace Xbat {

namespace XNorth {

MqttClient::MqttClient(string cid, string host, int port, string name)
        : mosqpp::mosquittopp(cid.c_str()), port_(port), name_(name) {
    trdMonitor_ = std::thread(&MqttClient::Monitor, this);
    threads_.push_back(std::move(trdMonitor_));
    lastNorthTime_ = 0;
    auto hts = Util::UtilString::splitString(host, ",");

    if (hts.size() <= 1) {
        hts = Util::UtilString::splitString(host, ";");
        if (hts.size() <= 1) {
            hts = Util::UtilString::splitString(host, ":");
        }
    }

    for (auto&& ip : hts) {
        if (!ip.empty()) {
            hosts_.push_back(ip);
        }
    }
    if (hts.size() == 0) {
        hosts_.push_back(host);
    }

    sendAllTele_ = true;
    sn_ = cid;
    topicReg_ = "mrpc/response/" + sn_ + "/xbt.v2.SouthCtrl/Register";
    topicPush_ = "xlink/v1/" + sn_ + "/bizmod.UpSide/PushValue";
    topicResource_ = "xlink/v1/" + sn_ + "/bizmod.UpSide/PushResource";
    topicSetMetric_ = "mrpc/request/" + sn_ + "/bizmod.DownSide/SetValue/";
    topSetMetricResp_ = "mrpc/response/" + sn_ + "/bizmod.DownSide/SetValue/";
    topicGetTele_ = "mrpc/request/" + sn_ + "/bizmod.DownSide/GetResource/";
    topGetTeleResp_ = "mrpc/response/" + sn_ + "/bizmod.DownSide/GetResource/";
    topicCapacitySetMetric_ = "mrpc/request/" + sn_ + "/bizmod.DownSide/BatchUpdateSetpoints/";
    topicCapacitySetMetricResp_ = "mrpc/response/" + sn_ + "/bizmod.DownSide/BatchUpdateSetpoints/";
    topicPubEvent_ = "xlink/v1/" + sn_ + "/bizmod.UpSide/PushEvent";

    xbat::RootAttributes ra;
    ra.set_device_id(cid.c_str());
    ra.set_name(name.c_str());
    auto net = Util::Network::GetNetWork();
    string ip = std::get<0>(net);
    if(0 == access("/proc/net/can",F_OK)){
        string card = "eth1";
        string result = Util::Exec::Run("cat /sys/class/net/eth0/operstate");
        if(std::string::npos != result.find("up")){
            card = "eth0";
        }

        result = Util::Exec::Run("cat /sys/class/net/bond0/operstate");
        if(std::string::npos != result.find("up")){
            card = "bond0";
        }
        ip = Util::Network::GetIpByName(card);
    }
    SPDLOG_TRACE("mqtt ip:{0}",ip);

    ra.set_addr(ip);

    password_ = ra.SerializeAsString();
    mosqpp::lib_init();  // Mandatory initialization for mosquitto library

    // client_id
    username_pw_set("register", password_.c_str());
    loop_start();

    connect_async(hosts_[hostIndex_].c_str(), port, 10);

    tHandle_ = 0;
}

MqttClient::~MqttClient() {
    running_ = false;
    for(auto &item: threads_){
        if(item.joinable()){
            item.join();
        }
    }
    threads_.clear();
    if (tHandle_ != 0) {
        pthread_cancel(tHandle_);
    }
    loop_stop(true);        // Kill the thread
    mosqpp::lib_cleanup();  // Mosquitto library cleanup
}

void MqttClient::Monitor() {
    int errNum = 0;
    int reConnectNum = 0;
    while (running_) {
        if (hosts_.size() <= 1) {
            return;
        }
        std::this_thread::sleep_for(500ms);
        if (connectStatus_) {
            errNum = 0;
            reConnectNum = 0;
        } else {
            errNum++;
            reConnectNum++;
        }
        if (errNum > 2 * 30) {  // 30 seconds

            if (hostIndex_ >= (hosts_.size() - 1)) {
                hostIndex_ = 0;
            } else {
                hostIndex_++;
            }

            SPDLOG_ERROR("mqtt reinitialise");

            int fdSock = socket();
            if (fdSock >= 0) close(fdSock);
            disconnect();
            reinitialise(sn_.c_str(), true);
            username_pw_set("register", password_.c_str());
            loop_start();

            regOK_ = false;
            connect_async(hosts_[hostIndex_].c_str(), port_, 10);
            errNum = 0;

            if (reConnectNum > 7200) {  //一小时重连不上，重启进程
                SPDLOG_ERROR("mqtt disconnect too long,reboot myself!");
                std::this_thread::sleep_for(30s);
                reConnectNum = 0;
//                exit(0);
            }
        }
    }
}

void MqttClient::MetricPublish() {
    int teleCount = 0;
    auto sendTeles = [&](std::vector<shared_ptr<Telemetry>>& teles) {
        if (teles.empty()) {
            return;
        }
        xbat::ResourceBundle rb;
        int num = 0;
        for (auto t : teles) {
            auto r = rb.add_resources();
            r->set_resource_id(t->ID());
            r->set_parent_id(t->PID());
            r->set_attributes(t->Attribute());
            if (t->IsDel() == 1) {
                teleCount--;
//                cout<<"del:"<<t->ID()<<endl;
                r->set_deleted(1);
            } else {
//                cout<<t->ID()<<endl;
                teleCount++;
            }
            num++;
            if (num > 1000) {
                auto size = rb.ByteSize();
                if (size >= sizeof(buffer_)) {
                    SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
                } else {
                    rb.SerializeToArray(buffer_, size);
                    int rc = publish(NULL, topicResource_.c_str(), size, buffer_, 1);
                    SPDLOG_DEBUG("mqtt publish rc:{0} message :{1} bytes", rc, size);
                }
                rb.clear_resources();
                num = 0;
            }
        }
        auto size = rb.ByteSize();
        if (size >= sizeof(buffer_)) {
            SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
        } else {
            rb.SerializeToArray(buffer_, size);
            int rc = publish(NULL, topicResource_.c_str(), size, buffer_, 1);
            SPDLOG_DEBUG("mqtt publish rc:{0} message :{1} bytes", rc, size);
        }
        SPDLOG_DEBUG("mqtt publish tele count:{0}", teleCount);
    };

    for (;;) {
        if (!running_) break;
        std::this_thread::sleep_for(50ms);
        if(false == connectStatus_){
            std::this_thread::sleep_for(50ms);
            continue;
        }
        if (sendAllTele_) {
            sendAllTele_ = false;
            teleCount = 0;
            publish(NULL, (topicResource_ + "/Xdr-Resource-Full-Dose").c_str(), 0,
                    nullptr, 0);
            auto teleAll = MetricManager::GetInstance().GetAllTelemetry();
            sendTeles(teleAll);

            publish(NULL, (topicResource_ + "/EOF").c_str(), 0, nullptr, 0);
            Xbat::GroupManager::GetInstance().UpdateMetric(1);
            Xbat::G3000Manager::GetInstance().UpdateMetric(1);
            SPDLOG_DEBUG("send all tele, tele num:{0}", teleCount);
        } else {
            auto teles = mq_->GetTelemetry();
            sendTeles(teles);
        }

        auto metrics = mq_->GetMetrics();
        if (regOK_ == false) {
            continue;
        }
        lastNorthTime_ = std::time(nullptr);

        if (metrics.empty()) continue;

        xbat::ValpkgBundle vb;

        int num = 0;
        for (auto m : metrics) {
            auto vp = vb.add_valpkgs();
            vp->set_resource_id(m->ID());
            vp->set_timestamp(m->Time());
            vp->set_status(m->State());
            vp->set_value(m->ValueTxt());

            // std::string mtid = m->ID();
            // // //1003 v_d1   1004 i_d1   11_0核容开始时间    1_10014_0 核容结束时间     1_11999_0蓄电池容量
            // if(string::npos != mtid.find("2_1001_0")){
            //     SPDLOG_DEBUG(" ++++++ push_value mqtt_push id:{0}  value:{1} float:{2}", m->ID(), m->ValueTxt(), m->ValueFloat() );
            // }
            num++;
            if (num > 1000) {
                auto size = vb.ByteSize();
                if (size >= sizeof(buffer_)) {
                    SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
                } else {
                    if(true == connectStatus_){
                        vb.SerializeToArray(buffer_, size);
                        publish(NULL, topicPush_.c_str(), size, buffer_, 1);
                        SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
                    }
                }
                vb.clear_valpkgs();
                num = 0;
            }
        }

        auto size = vb.ByteSize();
        if (size >= sizeof(buffer_)) {
            SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
        } else {
            if(true == connectStatus_){
                vb.SerializeToArray(buffer_, size);
                publish(NULL, topicPush_.c_str(), size, buffer_, 1);
            }
            // SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
        }
    }
}

static const std::string event_save_pth = "/xbrother/app/xbat/Data/Event/cap_event.txt";

void MqttClient::EventPublish() {
    for (;;) {
        if (!running_) break;
        std::this_thread::sleep_for(200ms);
        if (Xbat::Util::FileTool::FileExists(event_save_pth.c_str()) && true == connectStatus_ && true == regOK_) {
            std::ifstream output(event_save_pth, std::ios::out);
            if(!output){
                SPDLOG_ERROR("mqtt read cap_check event failed");
                continue;
            }
            std::streamsize f_size = output.tellg();
            output.read(event_buffer_, f_size);
            output.close();
            publish(NULL, topicPubEvent_.c_str(), f_size, event_buffer_, 1);
            Xbat::Util::FileTool::RemoveFile(event_save_pth.c_str());
        }else{
        std::shared_ptr<Capacity::Event> event_ptr = MetricManager::GetInstance().PopEvent();
        if (nullptr == event_ptr) {
            std::this_thread::sleep_for(200ms);
            continue;
        }
        xbat::Event event_pb;
        SPDLOG_INFO("mqtt after pop event");
        event_pb.set_guid(std::to_string(std::time(nullptr)));
        event_pb.set_resource_id(event_ptr->resource_id);
        event_pb.set_type(event_ptr->type);
        event_pb.set_level(event_ptr->level);
        event_pb.set_system_type(event_ptr->system_type);
        event_pb.set_event_kind(event_ptr->event_kind);
        event_pb.set_content(event_ptr->content);
        for (auto& stat : event_ptr->life_cycle){
            xbat::EventState* state_pb = event_pb.add_life_cycle();
            if(nullptr != stat && nullptr != state_pb ){
                state_pb->set_status(stat->status);
                state_pb->set_timestamp(stat->timestamp);
                state_pb->set_description(stat->description);
                state_pb->set_suggest(stat->suggest);
                state_pb->set_trigger(stat->trigger);
                state_pb->set_value(stat->value);
                state_pb->set_timestamp_ms(stat->timestamp_ms);
            }
        }
        auto size = event_pb.ByteSize();

        if (size >= sizeof(event_buffer_)) {
            SPDLOG_ERROR("mqtt event to big :{0} bytes", size);
        } else {
            if(true == connectStatus_ && true == regOK_){
                event_pb.SerializeToArray(event_buffer_, size);
                publish(NULL, topicPubEvent_.c_str(), size, event_buffer_, 1);
                SPDLOG_INFO("mqtt publish cap_check event {0} bytes", size);
            }else{
                std::ofstream output(event_save_pth,  std::ios::out);
                if(!output){
                    SPDLOG_ERROR("mqtt save cap_check event failed");
                    continue;
                }
                output.write(event_buffer_, size);
                output.close();
                SPDLOG_INFO("mqtt save cap_check event {0} bytes", size);

            }
        }
        }
    }
}

void MqttClient::on_connect(int rc) {
    if (rc == 0) {
        connectStatus_ = true;
        SPDLOG_INFO("mqtt connected:{0}:{1} registed:{2}", hosts_[hostIndex_], port_, regOK_);
        if (!regOK_) {
            subscribe(&midReg_, topicReg_.c_str(), 1);
        } else {
            subscribe(&midSetMetric_, (topicSetMetric_ + "#").c_str(), 0);
            int ts;
            subscribe(&ts, (topicGetTele_ + "#").c_str(), 0);
            sendAllTele_ = true;
            if (tHandle_ == 0) {
                mq_ = MetricManager::GetInstance().AddMetricQueue();
                if (mq_ != nullptr) {
                    thread trdPublish(&MqttClient::MetricPublish, this);
                    tHandle_ = trdPublish.native_handle();
                    threads_.push_back(std::move(trdPublish));

                    thread evtPublish(&MqttClient::EventPublish, this);
                    threads_.push_back(std::move(evtPublish));
                }
            }
        }
    } else {
        SPDLOG_ERROR("mqtt can not connect to:{0}:{1} error:{2}", hosts_[hostIndex_], port_, rc);
        connectStatus_ = false;
        if (rc == 4) {  // usr password wrong
            regOK_ = false;
            username_pw_set("register", password_.c_str());
        }
    }
}
void MqttClient::on_disconnect(int rc) {
    SPDLOG_ERROR("mqtt disconnected:{0}:{1} error:{2}", hosts_[hostIndex_], port_, rc);
    connectStatus_ = false;
}
void MqttClient::on_publish(int mid) {
    // std::cout << ">> myMosq - Message (" << mid << ") succeed to be published "
    //           << std::endl;
}

void MqttClient::on_subscribe(int, int /*qos_count*/, const int* /*granted_qos*/) {}
void MqttClient::on_message(const struct mosquitto_message* msg) {
    SPDLOG_INFO("onmessage mid:{0} topic:{1}", msg->mid, msg->topic);

    if (strncmp(msg->topic, topicReg_.c_str(), topicReg_.size()) == 0) {
        xbat::RegisterResponse reg;
        reg.ParseFromArray(msg->payload, msg->payloadlen);
        token_ = reg.token();
        username_pw_set(token_.c_str(), password_.c_str());
        SPDLOG_INFO("token : {0}", token_);
        regOK_ = true;

        reconnect_async();
    } else if (strncmp(msg->topic, topicSetMetric_.c_str(),
                       topicSetMetric_.size()) == 0) {
        xbat::Valpkg vp;
        vp.ParseFromArray(msg->payload, msg->payloadlen);
        auto rid = vp.resource_id();
        auto sv = vp.value();
        auto msgID = string(msg->topic + topicSetMetric_.size());
        SPDLOG_INFO("onmessage rid:{0} value:{1} msgid:{2}", rid, sv, msgID);

        auto& mm = MetricManager::GetInstance();

        int rc = mm.SetMetric(rid, sv);
        char payload[1];
        payload[0] = rc;
        if (rc == 0) {
            publish(NULL, (topSetMetricResp_ + msgID + "/OK").c_str(), 1, payload, 0);
        } else {
            publish(NULL, (topSetMetricResp_ + msgID + "/FAIL").c_str(), 1, payload,
                    0);
        }
        SPDLOG_INFO("onmessage rc:{0} ", rc);
    } else if (strncmp(msg->topic, topicGetTele_.c_str(), topicGetTele_.size()) ==
               0) {
        string topGetResource = msg->topic;
        string req = "request";
        topGetResource = topGetResource.replace(topGetResource.find("request"),
                                                req.size(), "response");
        topGetResource += "/OK";
        publish(NULL, topGetResource.c_str(), 0, NULL, 0);
        SPDLOG_INFO("onmessage topic:{0}", topGetResource);
        sendAllTele_ = true;
    } else if (strncmp(msg->topic, topicCapacitySetMetric_.c_str(), topicCapacitySetMetric_.size()) == 0) {
        SPDLOG_INFO(" ------ onmessage topic:{0}", msg->topic);
        auto msgID = string(msg->topic + topicCapacitySetMetric_.size());

        xbat::BatchUpdateSetpointsRequest points;
        xbat::BatchUpdateSetpointsResponse ptsRsp;
        points.ParseFromArray(msg->payload, msg->payloadlen);

        //todo
        SPDLOG_INFO(" ------ print BatchUpdateSetpointsRequest={0} ", points.DebugString());
        auto& ecc = ECCVerify::GetInstance();
        bool isSucc = ecc.isVerifySucc(points);
        SPDLOG_INFO(" ------ Verify result = {0} ", isSucc);
        //

        int size = points.setpoints().size();
        int rc = 0;
        auto& mm = MetricManager::GetInstance();
        string switch_key = "";
        string switch_val = "";
        for (int i = 0; i < size;i++){
            xbat::Setpoint pt = points.setpoints()[i];
            string rid = pt.name();
            string sv = pt.value();

            if(string::npos != rid.find("3_1009_0") || string::npos != rid.find("3_2009_0")||
               string::npos != rid.find("3_1010_0") || string::npos != rid.find("3_2010_0")){
                switch_key = rid;
                switch_val = sv;
                SPDLOG_INFO("storage for last cap set metric id:{0}  value:{1}", rid,sv);
                continue;
            }
            SPDLOG_INFO("onmessage cap set metric id:{0}  value:{1}", rid,sv);

            rc = mm.SetMetric(rid, sv);
            auto rst = ptsRsp.add_results();
            rst->set_name(rid);
            xbat::Status *err = rst->mutable_error();
            err->set_code(0);
            rst->set_value(sv);
        }
        if("" != switch_key) {
            SPDLOG_INFO("onmessage cap switch metric id:{0}  value:{1}", switch_key,switch_val);

            int rc = mm.SetMetric(switch_key, switch_val);
            auto rst = ptsRsp.add_results();
            rst->set_name(switch_key);
            xbat::Status *err = rst->mutable_error();
            err->set_code(0);
            rst->set_value(switch_val);
        }
        int size_s = ptsRsp.ByteSize();
        memset(buffer_, 0, 512 * 1024);
        ptsRsp.SerializeToArray(buffer_, size_s);

        std::string pub_topic = topicCapacitySetMetricResp_ + msgID + "/OK";
        SPDLOG_INFO("response before pub topic:{0}  size:{1}", pub_topic, size_s);
        int pub_ret =  publish(NULL, pub_topic.c_str(), size_s, buffer_, 1);
        SPDLOG_INFO("response pub ret:{0} ", pub_ret);
    } 
}

int MqttClient::Start() {
    return 0;
}

int MqttClient::Stop() {
    return 0;
}

void MqttClient::CheckIPWhiteList() {
    return;
}

bool MqttClient::GetConnectStatus() {
    return connectStatus_;
}

int MqttClient::GetLastNorthTime() {
    return lastNorthTime_;
}

}
}
