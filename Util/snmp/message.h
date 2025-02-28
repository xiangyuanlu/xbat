//
// Created by zhangyongchang on 2019/11/11.
//

#ifndef SNMP_MESSAGE_H
#define SNMP_MESSAGE_H

#include <vector>
#include <string>
#include <memory>

#include "types.h"
#include "pdu.h"

class IMessage {
  public:
    IMessage() {};
    virtual ~IMessage() {};

    virtual bool Init(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg) = 0;
    virtual int Version() = 0;
    virtual void SetVersion(int ver) = 0;
    virtual PduV1 &GetPdu() = 0;
    virtual int Parse(const SNMPArguments &args, std::vector<cbyte> &buf) = 0;
    virtual int Build(std::vector<cbyte> &varbinds, std::vector<cbyte> &buf) = 0;
    virtual int CheckMessage(const SNMPArguments &args) = 0;
};

class MessageV1 : public IMessage {
public:
    MessageV1();
    ~MessageV1() override;

    bool Init(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg) override;
    int Version() override;
    void SetVersion(int ver) override;
    PduV1 &GetPdu() override;
    int Parse(const SNMPArguments &args, std::vector<cbyte> &buf) override;
    int Build(std::vector<cbyte> &varbinds, std::vector<cbyte> &buf) override;
    int CheckMessage(const SNMPArguments &args) override;

private:
    bool preParse();

    int version_;
    asn_ber *msg_tlv_;
    asn_ber *ver_tlv_;
    asn_ber *com_tlv_;
    asn_ber *pdu_tlv_;
    string community_;
    PduV1 pdu_;
    std::vector<cbyte> msg_bytes_;
};

struct GlobalDataV3 {
    int message_id_;
    int message_max_size_;
    cbyte message_flags_;
    int security_model_;

    GlobalDataV3() : message_id_(0), message_max_size_(484), message_flags_(0x00), security_model_(0) {

    };

    bool ReportAble() {
        return (message_flags_ & 0x04) == 0x04;
    };

    cbyte ScopedFlag() {
        return message_flags_ & 0x03;
    };

    bool Authentication() {
        return (message_flags_ & 0x01) == 0x01;
    };

    bool Privacy() {
        return (message_flags_ & 0x02) == 0x02;
    };

    int len() {
        int tag_len = 0;
        tag_len += ber_tag_int_size(message_id_);
        tag_len += ber_tag_int_size(message_max_size_);
        tag_len += 3; //message_flags_
        tag_len += ber_tag_int_size(security_model_);

        return tag_len;
    }
};

// usm (User-base Security Model)基于用户的安全模型
struct SecurityParameterV3 {
    int auth_engine_boots;
    int auth_engine_time;
    string auth_engine_id;  //snmp_engine_id
    string user_name_;
    std::vector<cbyte> auth_parameter_;
    std::vector<cbyte> priv_parameter;

    SecurityParameterV3() : auth_engine_time(0), auth_engine_boots(1) {

    };

    int len() {
        int tag_len = 0;
        tag_len += ber_tag_int_size(auth_engine_boots);
        tag_len += ber_tag_int_size(auth_engine_time);
        //engine id
        tag_len += 1;
        tag_len += ber_len_len(auth_engine_id.size());
        tag_len += auth_engine_id.size();
        //name
        tag_len += 1;
        tag_len += ber_len_len(user_name_.size());
        tag_len += user_name_.size();
        //
        tag_len += 1;
        tag_len += ber_len_len(auth_parameter_.size());
        tag_len += auth_parameter_.size();
        //
        tag_len += 1;
        tag_len += ber_len_len(priv_parameter.size());
        tag_len += priv_parameter.size();

        return tag_len;
    }
};

class MessageV3 : public IMessage {
public:
    MessageV3();
    ~MessageV3() override;

    bool Init(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg) override;
    int Version() override;
    void SetVersion(int ver) override;
    int Parse(const SNMPArguments &args, std::vector<cbyte> &buf) override;
    PduV1 &GetPdu() override;
    int Build(std::vector<cbyte> &varbinds, std::vector<cbyte> &buf) override;
    int CheckMessage(const SNMPArguments &args) override;
    int GetMessageID();
    cbyte GetMessageFlag();

private:
    bool preParse();
    int parseGloablData();
    int parseSecurityParameters();
    int parseScopedPdu();

private:
    bool pdu_scoped_flag_;
    int version_;
    asn_ber *msg_tlv_;
    asn_ber *ver_tlv_;
    asn_ber *global_tlv_;
    asn_ber *param_tlv_;
    asn_ber *scoped_pdu_tlv_;
    string context_engine_id_;
    string context_name_;
    GlobalDataV3 global_data_v3_;
    SecurityParameterV3 sec_param_usm_v3_;
    PduV1 pdu_;
    std::vector<cbyte> msg_bytes_;
};

#endif //SNMP_MESSAGE_H
