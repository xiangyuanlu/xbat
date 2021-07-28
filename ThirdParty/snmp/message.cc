//
// Created by zhangyongchang on 2019/11/11.
//

#include "message.h"

#include <cstring>
#include <math.h>

#include "lib/log/log.h"

#include "tlv_pool.h"
#include "usm.h"

using namespace xbrother;

MessageV1::MessageV1() :
  version_(SNMP_VERSION_2C),
  msg_tlv_(nullptr),
  ver_tlv_(nullptr),
  com_tlv_(nullptr),
  pdu_tlv_(nullptr) {

}

MessageV1::~MessageV1() {
    if (ver_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(ver_tlv_);
    }
    if (com_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(com_tlv_);
    }
    if (pdu_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(pdu_tlv_);
    }
    if (msg_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(msg_tlv_);
    }
}

bool MessageV1::Init(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg) {
    community_ = args.Community;
    return true;
}

int MessageV1::Version() {
    return version_;
}

void MessageV1::SetVersion(int ver) {
    version_ = ver;
}

int MessageV1::Parse(const SNMPArguments &args, std::vector<byte> &buf) {
    int data_len = 0;
    byte *buf_ptr = nullptr;
    msg_bytes_.swap(buf);
    if (!preParse()) {
        return ERROR_MSG_PARSE;
    }
    if (!ber_parse_sequence(msg_bytes_.data(), msg_bytes_.size(), *msg_tlv_)) {
        Errorf("parse start failed: tag(%d) len(%d) len_len(%d) data_len(%d)", msg_tlv_->tag, msg_tlv_->len, msg_tlv_->len_len, msg_bytes_.size());
        return ERROR_VERSION;
    }
    data_len = msg_tlv_->len;
    //解析版本号
    if (!ber_parse_int(msg_tlv_->value, msg_tlv_->len, *ver_tlv_, &version_)) {
        Errorf("parse version failed: tag(%d) len(%d) len_len(%d) data_len(%d)", ver_tlv_->tag, ver_tlv_->len, ver_tlv_->len_len, msg_tlv_->len);
        return ERROR_BER_PARSE;
    }
    if ((version_ != SNMP_VERSION_1) && (version_ != SNMP_VERSION_2C)) {
        return ERROR_VERSION;
    }
    //解析团体
    data_len -= ver_tlv_->ber_len();
    buf_ptr = ver_tlv_->value + ver_tlv_->len;
    if (!ber_parse_string(buf_ptr, data_len, *com_tlv_)) {
        Errorf("parse community failed: tag(%d) len(%d) len_len(%d) data_len(%d)", com_tlv_->tag, com_tlv_->len,com_tlv_->len_len, data_len);
        return ERROR_BER_PARSE;
    }
    string recv_community;
    if (com_tlv_->len > 0) {
        recv_community.assign((const char *) com_tlv_->value, com_tlv_->len);
    }
    if (recv_community != args.Community) {
        Errorf("community wrong:%s", recv_community.c_str());
        return ERROR_MSG_PARSE;
    }
    //PDU
    data_len -= com_tlv_->ber_len();
    buf_ptr += com_tlv_->ber_len();
    if (!ber_parse(buf_ptr, data_len, *pdu_tlv_)) {
        Errorf("parse pdu failed: tag(%d) len(%d) len_len(%d) data_len(%d)", pdu_tlv_->tag, pdu_tlv_->len,pdu_tlv_->len_len, data_len);
        return ERROR_BER_PARSE;
    }
    return pdu_.Parse(*pdu_tlv_);
}

bool MessageV1::preParse() {
    if (msg_tlv_ == nullptr) {
        msg_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    if (ver_tlv_ == nullptr) {
        ver_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    if (com_tlv_ == nullptr) {
        com_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    if (pdu_tlv_ == nullptr) {
        pdu_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    return true;
}

PduV1 &MessageV1::GetPdu() {
    return pdu_;
}

int MessageV1::Build(std::vector<byte> &varbinds, std::vector<byte> &buf) {
    int pos = 0;
    int ret = 0;
    int msg_len = 0;
    int msg_size = 0;
    //build pdu
    ret = pdu_.Build(varbinds, pos);
    if (ret != ERROR_OK) {
        return ret;
    }

    //pud len
    msg_len += varbinds.size() - pos;
    //ver len
    msg_len += 3;
    // com len
    msg_len += 1;
    msg_len += ber_len_len(community_.size());
    msg_len += community_.size();
    // msg len
    msg_size = 1;
    msg_size += ber_len_len(msg_len);
    msg_size += msg_len;

    //build msg
    buf.reserve(msg_size + 8);
    buf.push_back(TAG_SEQUENCE);
    ber_build_len(msg_len, buf);
    ////build ver
    buf.push_back(TAG_INTEGER);
    buf.push_back(0x01);
    buf.push_back(version_ & 0xFF);
    ////build com
    buf.push_back(TAG_OCTET_STRING);
    ber_build_len(community_.size(), buf);
    buf.insert(buf.end(), community_.begin(), community_.end());
    ////add pud value
    buf.insert(buf.end(), varbinds.begin() + pos, varbinds.end());

    return ERROR_OK;
}

int MessageV1::CheckMessage(const SNMPArguments &args) {
    return ERROR_OK;
}

MessageV3::MessageV3() :
  pdu_scoped_flag_(false),
  version_(SNMP_VERSION_3),
  msg_tlv_(nullptr),
  ver_tlv_(nullptr),
  global_tlv_(nullptr),
  param_tlv_(nullptr),
  scoped_pdu_tlv_(nullptr),
  global_data_v3_() {

}

MessageV3::~MessageV3() {
    if (ver_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(ver_tlv_);
    }
    if (global_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(global_tlv_);
    }
    if (param_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(param_tlv_);
    }
    if (msg_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(msg_tlv_);
    }
    if (scoped_pdu_tlv_) {
        TlvPoolHelper::getHelper().getPool().release(scoped_pdu_tlv_);
    }
}

int MessageV3::Version() {
    return version_;
}

void MessageV3::SetVersion(int ver) {
    version_ = ver;
}

int MessageV3::Parse(const SNMPArguments &args, std::vector<byte> &buf) {
    int data_len = 0;
    byte *buf_ptr = nullptr;
    int ret;
    msg_bytes_.swap(buf);

    if (!preParse()) {
        return ERROR_MSG_PARSE;
    }

    if (!ber_parse_sequence(msg_bytes_.data(), msg_bytes_.size(), *msg_tlv_)) {
        Errorf("parse start failed: tag(%d) len(%d) len_len(%d) data_len(%d)", msg_tlv_->tag, msg_tlv_->len,
               msg_tlv_->len_len, msg_bytes_.size());
        return ERROR_VERSION;
    }
    data_len = msg_tlv_->len;
    //解析版本号
    if (!ber_parse_int(msg_tlv_->value, msg_tlv_->len, *ver_tlv_, &version_)) {
        Errorf("parse version failed: tag(%d) len(%d) len_len(%d) data_len(%d)", ver_tlv_->tag, ver_tlv_->len,
               ver_tlv_->len_len, data_len);
        return ERROR_BER_PARSE;
    }
    if (version_ != SNMP_VERSION_3) {
        return ERROR_VERSION;
    }
    //global data
    data_len -= ver_tlv_->ber_len();
    buf_ptr = ver_tlv_->value + ver_tlv_->len;
    if (!ber_parse_sequence(buf_ptr, data_len, *global_tlv_)) {
        Errorf("parse global failed: tag(%d) len(%d) len_len(%d) data_len(%d)", global_tlv_->tag, global_tlv_->len,
               global_tlv_->len_len, data_len);
        return ERROR_BER_PARSE;
    }
    ret = parseGloablData();
    if (ret != ERROR_OK) {
        return ret;
    }
    //security parameters
    data_len -= global_tlv_->ber_len();
    buf_ptr += global_tlv_->ber_len();
    if (!ber_parse(buf_ptr, data_len, *param_tlv_)) {
        Errorf("parse param failed: tag(%d) len(%d) len_len(%d) data_len(%d)", param_tlv_->tag, param_tlv_->len,
               param_tlv_->len_len, data_len);
        return ERROR_BER_PARSE;
    }
    if (parseSecurityParameters() != ERROR_OK) {
        return ERROR_BER_PARSE;
    }
    //ScopedPdu
    data_len -= param_tlv_->ber_len();
    buf_ptr += param_tlv_->ber_len();
    if (!ber_parse(buf_ptr, data_len, *scoped_pdu_tlv_)) {
        Errorf("parse scoped pdu failed: tag(%d) len(%d) len_len(%d) data_len(%d)", scoped_pdu_tlv_->tag, scoped_pdu_tlv_->len,
               scoped_pdu_tlv_->len_len, data_len);
        return ERROR_BER_PARSE;
    }
    return parseScopedPdu();
}

PduV1 &MessageV3::GetPdu() {
    return pdu_;
}

int MessageV3::Build(std::vector<byte> &varbinds, std::vector<byte> &buf) {
    int pos = 0;
    int ret = 0;
    int msg_len = 0;
    int msg_size = 0;
    int scoped_pdu_len = 0;
    int global_data_len = 0;
    int sec_param_len = 0;
    int sec_param_size = 0;
    int auth_param_pos = 0;
    std::vector<byte> scoped_pdu_buf;
    //build pdu
    ret = pdu_.Build(varbinds, pos);
    if (ret != ERROR_OK) {
        return ret;
    }
    //scoped pdu
    ////context engined id
    scoped_pdu_len += 1;
    scoped_pdu_len += ber_len_len(context_engine_id_.size());
    scoped_pdu_len += context_engine_id_.size();
    ////context name
    scoped_pdu_len += 1;
    scoped_pdu_len += ber_len_len(context_name_.size());
    scoped_pdu_len += context_name_.size();
    ////pud len
    scoped_pdu_len += varbinds.size() - pos;

    //build scoped pdu
    scoped_pdu_buf.reserve(17 + ber_len_len(scoped_pdu_len) + scoped_pdu_len);
    scoped_pdu_buf.push_back(TAG_SEQUENCE);
    ber_build_len(scoped_pdu_len, scoped_pdu_buf);
    ////engined id
    scoped_pdu_buf.push_back(TAG_OCTET_STRING);
    ber_build_len(context_engine_id_.size(), scoped_pdu_buf);
    if (!context_engine_id_.empty()) {
    scoped_pdu_buf.insert(scoped_pdu_buf.end(), context_engine_id_.begin(), context_engine_id_.end());
    }
    ////context name
    scoped_pdu_buf.push_back(TAG_OCTET_STRING);
    ber_build_len(context_name_.size(), scoped_pdu_buf);
    if (!context_name_.empty()) {
        scoped_pdu_buf.insert(scoped_pdu_buf.end(), context_name_.begin(), context_name_.end());
    }
    ////pdu
    scoped_pdu_buf.insert(scoped_pdu_buf.end(), varbinds.begin() + pos, varbinds.end());

    if (global_data_v3_.Privacy()) {
        if ((scoped_pdu_buf.size() % 8) != 0) {
            scoped_pdu_buf.insert(scoped_pdu_buf.end(), (scoped_pdu_buf.size() % 8), 0x00);
        }
        UsmHelper::getHelper().getUsm().Encrypt(scoped_pdu_buf, sec_param_usm_v3_.priv_parameter, scoped_pdu_buf);
        msg_len += 1;
        msg_len += ber_len_len(scoped_pdu_buf.size());
        msg_len += scoped_pdu_buf.size();
    } else {
        msg_len += scoped_pdu_buf.size();
    }
    {
        std::vector<byte> v_t;
        varbinds.swap(v_t);
    }

    //global data
    global_data_len = global_data_v3_.len();
    msg_len += 1;
    msg_len += ber_len_len(global_data_len);
    msg_len += global_data_len;
    //sec param
    sec_param_len = sec_param_usm_v3_.len();
    sec_param_size += 1 + ber_len_len(sec_param_len) + sec_param_len;

    msg_len += 1;
    msg_len += ber_len_len(sec_param_size);
    msg_len += sec_param_size;
    //ver len
    msg_len += 3;

    // msg size
    msg_size = 1;
    msg_size += ber_len_len(msg_len);
    msg_size += msg_len;

    //build msg
    buf.reserve(msg_size + 8);
    buf.push_back(TAG_SEQUENCE);
    ber_build_len(msg_len, buf);
    ////build ver
    buf.push_back(TAG_INTEGER);
    buf.push_back(0x01);
    buf.push_back(version_ & 0xFF);
    ////build global data
    buf.push_back(TAG_SEQUENCE);
    ber_build_len(global_data_len, buf);
    //////
    ber_build_int(global_data_v3_.message_id_, buf);
    ber_build_int(global_data_v3_.message_max_size_, buf);
    buf.push_back(TAG_OCTET_STRING);
    buf.push_back(0x01);
    buf.push_back(global_data_v3_.message_flags_);
    ber_build_int(global_data_v3_.security_model_, buf);
    ////build security parameters
    buf.push_back(TAG_OCTET_STRING);
    ber_build_len(sec_param_size, buf);
    buf.push_back(TAG_SEQUENCE);
    ber_build_len(sec_param_len, buf);
    //////AUTH ENGINE ID
    buf.push_back(TAG_OCTET_STRING);
    ber_build_len(sec_param_usm_v3_.auth_engine_id.size(), buf);
    if (!sec_param_usm_v3_.auth_engine_id.empty()) {
        buf.insert(buf.end(), sec_param_usm_v3_.auth_engine_id.begin(), sec_param_usm_v3_.auth_engine_id.end());
    }
    //////BOOTS
    ber_build_int(sec_param_usm_v3_.auth_engine_boots, buf);
    //////Time
    ber_build_int(sec_param_usm_v3_.auth_engine_time, buf);
    //////user name
    buf.push_back(TAG_OCTET_STRING);
    ber_build_len(sec_param_usm_v3_.user_name_.size(), buf);
    if (!sec_param_usm_v3_.user_name_.empty()) {
        buf.insert(buf.end(), sec_param_usm_v3_.user_name_.begin(), sec_param_usm_v3_.user_name_.end());
    }
    //////auth param
    buf.push_back(TAG_OCTET_STRING);
    ber_build_len(sec_param_usm_v3_.auth_parameter_.size(), buf);
    auth_param_pos = buf.size();
    if (!sec_param_usm_v3_.auth_parameter_.empty()) {
        buf.insert(buf.end(), sec_param_usm_v3_.auth_parameter_.begin(), sec_param_usm_v3_.auth_parameter_.end());
    }
    //////priv param
    buf.push_back(TAG_OCTET_STRING);
    ber_build_len(sec_param_usm_v3_.priv_parameter.size(), buf);
    if (!sec_param_usm_v3_.priv_parameter.empty()) {
        buf.insert(buf.end(), sec_param_usm_v3_.priv_parameter.begin(), sec_param_usm_v3_.priv_parameter.end());
    }
    ////scoped pud
    if (global_data_v3_.Privacy()) {
        buf.push_back(TAG_OCTET_STRING);
        ber_build_len(scoped_pdu_buf.size(), buf);
    }
    buf.insert(buf.end(), scoped_pdu_buf.begin(), scoped_pdu_buf.end());


    if (global_data_v3_.Authentication()) {
        UsmHelper::getHelper().getUsm().CallMac(buf, sec_param_usm_v3_.auth_parameter_);
        for (int i = 0; i < sec_param_usm_v3_.auth_parameter_.size(); ++i) {
            buf[auth_param_pos + i] = sec_param_usm_v3_.auth_parameter_[i];
        }
    }
    return ERROR_OK;
}

bool MessageV3::Init(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg) {
    global_data_v3_.message_max_size_ = args.MessageMaxSize;
    global_data_v3_.security_model_ = SNMP_SEC_MODEL_USM;

    sec_param_usm_v3_.auth_engine_id = args.SecurityEngineId;
    sec_param_usm_v3_.user_name_ = args.UserName;
    sec_param_usm_v3_.auth_engine_boots = args.authEngineBoots;
    sec_param_usm_v3_.auth_engine_time = args.authEngineTime;

    context_name_ = args.ContextName;
    context_engine_id_ = args.ContextEngineId;

    auto *msg_v3 = dynamic_cast<MessageV3 *>(recv_msg.get());
    if (msg_v3 != nullptr) {
        global_data_v3_.message_id_ = msg_v3->GetMessageID();
        global_data_v3_.message_flags_ = msg_v3->GetMessageFlag() & 0x03;
    } else {
        global_data_v3_.message_flags_ = args.SecurityLevel | 0x04;
        global_data_v3_.message_id_ = args.authEngineTime;
    }
    if (global_data_v3_.Authentication()) {
        if (args.AuthProtocol == "MD5") {
            sec_param_usm_v3_.auth_parameter_.resize(12, 0);
        } else {
            sec_param_usm_v3_.auth_parameter_.resize(20, 0);
        }
    }
    if (global_data_v3_.Privacy()) {
        sec_param_usm_v3_.priv_parameter.resize(8, 0);
        memcpy(sec_param_usm_v3_.priv_parameter.data(), &args.authEngineBoots, sizeof(args.authEngineBoots));
        memcpy(sec_param_usm_v3_.priv_parameter.data() + 4, &args.authEngineTime, sizeof(args.authEngineTime));
    }

    return true;
}

bool MessageV3::preParse() {
    if (msg_tlv_ == nullptr) {
        msg_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    if (ver_tlv_ == nullptr) {
        ver_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    if (global_tlv_ == nullptr) {
        global_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    if (param_tlv_ == nullptr) {
        param_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    if (scoped_pdu_tlv_ == nullptr) {
        scoped_pdu_tlv_ = TlvPoolHelper::getHelper().getPool().get();
    }
    return true;
}

int MessageV3::parseGloablData() {
    if (global_tlv_ == nullptr) {
        return ERROR_BER_PARSE;
    }
    asn_ber tlv;
    //id
    int data_len = global_tlv_->len;
    if (!ber_parse_int(global_tlv_->value, data_len, tlv, &global_data_v3_.message_id_)) {
        return ERROR_BER_PARSE;
    }

    //msg size
    data_len -= tlv.ber_len();
    if (!ber_parse_int(tlv.value + tlv.len, data_len, tlv, &global_data_v3_.message_max_size_)) {
        return ERROR_BER_PARSE;
    }

    //
    data_len -= tlv.ber_len();
    if (!ber_parse_string(tlv.value + tlv.len, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    if (tlv.len <= 0) {
        return ERROR_BER_PARSE;
    }
    global_data_v3_.message_flags_ = tlv.value[0];

    //sec model
    data_len -= tlv.ber_len();
    if (!ber_parse_int(tlv.value + tlv.len, data_len, tlv, &global_data_v3_.security_model_)) {
        return ERROR_BER_PARSE;
    }

    return ERROR_OK;
}

int MessageV3::parseSecurityParameters() {
    if (param_tlv_ == nullptr) {
        return ERROR_BER_PARSE;
    }

    asn_ber tlv;
    int data_len = param_tlv_->len;
    byte *buf_ptr = nullptr;
    if (!ber_parse_sequence(param_tlv_->value, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }

    //engine_id
    data_len = tlv.len;
    buf_ptr = tlv.value;
    if (!ber_parse_string(buf_ptr, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    if (tlv.len > 0) {
        sec_param_usm_v3_.auth_engine_id.assign((const char *) tlv.value, tlv.len);
    }
    //engine boots
    data_len -= tlv.ber_len();
    buf_ptr += tlv.ber_len();
    if (!ber_parse_int(buf_ptr, data_len, tlv, &sec_param_usm_v3_.auth_engine_boots)) {
        return ERROR_BER_PARSE;
    }
    //engine time
    data_len -= tlv.ber_len();
    buf_ptr += tlv.ber_len();
    if (!ber_parse_int(buf_ptr, data_len, tlv, &sec_param_usm_v3_.auth_engine_time)) {
        return ERROR_BER_PARSE;
    }
    //user name
    data_len -= tlv.ber_len();
    buf_ptr += tlv.ber_len();
    if (!ber_parse_string(buf_ptr, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    if (tlv.len > 0) {
        sec_param_usm_v3_.user_name_.assign((const char *) tlv.value, tlv.len);
    }
    //
    data_len -= tlv.ber_len();
    buf_ptr += tlv.ber_len();
    if (!ber_parse_string(buf_ptr, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    if (tlv.len > 0) {
        sec_param_usm_v3_.auth_parameter_.insert(sec_param_usm_v3_.auth_parameter_.begin(), tlv.value, tlv.value + tlv.len);
    }
    //
    data_len -= tlv.ber_len();
    buf_ptr += tlv.ber_len();
    if (!ber_parse_string(buf_ptr, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    if (tlv.len > 0) {
        sec_param_usm_v3_.priv_parameter.insert(sec_param_usm_v3_.priv_parameter.begin(), tlv.value, tlv.value + tlv.len);
    }
    return ERROR_OK;
}

int MessageV3::parseScopedPdu() {
    if (scoped_pdu_tlv_ == nullptr) {
        return ERROR_BER_PARSE;
    }
    asn_ber tlv;
    if (scoped_pdu_tlv_->tag == TAG_OCTET_STRING) {
        //解密
        UsmHelper::getHelper().getUsm().Decrypt(scoped_pdu_tlv_->value, scoped_pdu_tlv_->len,
                                                sec_param_usm_v3_.priv_parameter, scoped_pdu_tlv_->value);
        if (!ber_parse_sequence(scoped_pdu_tlv_->value, scoped_pdu_tlv_->len, tlv)) {
            return ERROR_BER_PARSE;
        }
    } else if (scoped_pdu_tlv_->tag == TAG_SEQUENCE) {
        tlv.tag = scoped_pdu_tlv_->tag;
        tlv.len_len = scoped_pdu_tlv_->len_len;
        tlv.len = scoped_pdu_tlv_->len;
        tlv.value = scoped_pdu_tlv_->value;
    } else {
        return ERROR_BER_PARSE;
    }
    //
    byte *buf_ptr = tlv.value;
    int data_len = tlv.len;
    if (!ber_parse_string(buf_ptr, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    if (tlv.len > 0) {
        context_engine_id_.assign((const char *) tlv.value, tlv.len);
    }
    //
    data_len -= tlv.ber_len();
    buf_ptr += tlv.ber_len();
    if (!ber_parse_string(buf_ptr, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    if (tlv.len > 0) {
        context_name_.assign((const char *) tlv.value, tlv.len);
    }
    //
    data_len -= tlv.ber_len();
    buf_ptr += tlv.ber_len();
    if (!ber_parse(buf_ptr, data_len, tlv)) {
        return ERROR_BER_PARSE;
    }
    return pdu_.Parse(tlv);
}

int MessageV3::CheckMessage(const SNMPArguments &args) {
    //可靠引擎获取 UserName 长度为0, auth_engine_id 长度为0
    if ((global_data_v3_.ScopedFlag() == 0x00 && sec_param_usm_v3_.user_name_.empty()
       && sec_param_usm_v3_.auth_engine_id.empty()) || sec_param_usm_v3_.auth_engine_id != args.SecurityEngineId) {
        return ERROR_REPORT_ENGINE_ID;
    }

    if (sec_param_usm_v3_.user_name_ != args.UserName) {
        return ERROR_REPORT_USER_NAME;
    }

    //时间同步
    if ((sec_param_usm_v3_.auth_engine_boots == 0 && sec_param_usm_v3_.auth_engine_time == 0)
      || abs(args.authEngineTime - sec_param_usm_v3_.auth_engine_time) > USM_TIME_WINDOW) {
        return ERROR_REPORT_TIME_WINDOW;
    }

    //时间同步
    return ERROR_OK;
}

int MessageV3::GetMessageID() {
    return global_data_v3_.message_id_;
}

byte MessageV3::GetMessageFlag() {
    return global_data_v3_.message_flags_;
}
