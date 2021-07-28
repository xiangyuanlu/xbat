//
// Created by zhangyongchang on 2019/11/19.
//

#ifndef SNMP_TEST_SNMP_H
#define SNMP_TEST_SNMP_H

#include <string>
#include <memory>

#include "types.h"
#include "usm.h"
#include "tlv_pool.h"
#include "message.h"

struct VarBindRequest {
    asn_ber oid;
    asn_ber value;
    std::vector<byte> oid_buf;
    std::vector<byte> value_buf;
};

class IOidValue {
  public:
    IOidValue() {};
    virtual ~IOidValue() {};

    virtual int GetOidIndex(asn_ber *oid) = 0;
    virtual int GetOidNextIndex(asn_ber *oid) = 0;
    virtual int GetVarBindSize(int index) = 0;
    virtual int GetOidValue(int index, vector<byte> &buf) = 0;
};

int snmp_init(const SNMPArguments &args);

shared_ptr<IMessage> ParseMessage(const SNMPArguments &args, vector<byte> &buf);

int BuildResponse(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg,
                  const shared_ptr<IOidValue> &oid_value, vector<byte> &buf);

int BuildReport(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg,
                int error_code, std::vector<byte> &buf);

int BuildGet(const SNMPArguments &args, int request_id, int var_bind_len,
             const std::vector<VarBindRequest *> &req_oid, std::vector<byte> &buf);

#endif //SNMP_TEST_SNMP_H
