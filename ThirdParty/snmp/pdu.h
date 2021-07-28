//
// Created by zhangyongchang on 2019/11/11.
//

#ifndef SNMP_PDU_H
#define SNMP_PDU_H

#include <vector>
#include <memory>


#include "asn1.h"
#include "types.h"

struct VarBind {
    asn_ber *tlv;
    asn_ber *oid;
    asn_ber *value;
};

// The PduV1 is used by SNMP V1 and V2c, other than the SNMP V1 Trap
class PduV1 {
public:
    PduV1();
    ~PduV1();

    byte PduType();
    void SetPduType(byte t);
    int RequestId();
    void SetRequestId(int id);
    int ErrorStatus();
    void SetErrorStatus(int err_status);
    int ErrorIndex();
    void SetErrorIndex(int err_index);
    void SetNonrepeaters(int v);
    void SetMaxRepetitions(int v);
    std::vector<VarBind *> &GetVarBind();
    int Parse(const asn_ber &tlv);
    int Build(std::vector<byte> &varbinds, int &pos);

private:
    bool preParse();
    bool createVarBinds(int count);

private:
    byte type_;
    int request_id_;
    int error_status_;
    int error_index_;
    asn_ber *id_tlv_;
    asn_ber *status_tlv_;
    asn_ber *index_tlv_;
    asn_ber *var_binds_tlv_;
    byte *var_binds_buf_;
    byte *pdu_ptr_;
    std::vector<VarBind *> var_binds_;
};

class ScopedPdu {
public:
    ScopedPdu();
    ~ScopedPdu();

    byte PduType();
    int RequestId();
    void SetRequestId(int id);
    int ErrorStatus();
    void SetErrorStatus(int err_status);
    int ErrorIndex();
    void SetErrorIndex(int err_index);
    void SetNonrepeaters(int v);
    void SetMaxRepetitions(int v);
    void AppendVarBind(shared_ptr<VarBind> &oid);

private:
    byte type_;
    int request_id_;
    int error_status_;
    int error_index_;
    std::vector<shared_ptr<VarBind>> var_binds_;
    std::vector<byte> context_engine_id_;
    std::vector<byte> context_name_;
};

#endif //SNMP_PDU_H
