//
// Created by zhangyongchang on 2019/11/19.
//

#include "snmp.h"

int snmp_init(const SNMPArguments &args) {
    TlvPoolHelper::getHelper();
    UsmHelper::getHelper().getUsm().Init(args);
    return 0;
}

int getMsgVer(const cbyte *data, int data_len, int &ver) {
    asn_ber tlv;
    if (!ber_parse_sequence(data, data_len, tlv)) {
        return ERROR_VERSION;
    }
    //解析版本号
    if (!ber_parse_int(tlv.value, tlv.len, tlv, &ver)) {
        return ERROR_BER_PARSE;
    }
    return ERROR_OK;
}

shared_ptr<IMessage> ParseMessage(const SNMPArguments &args, std::vector<cbyte> &buf) {
    shared_ptr<IMessage> msg = nullptr;
    int ret, ver;

    //version
    if (getMsgVer(buf.data(), buf.size(), ver) != ERROR_OK) {
        return nullptr;
    }

    //V3
    if (ver == SNMP_VERSION_3) {
        msg = make_shared<MessageV3>();
        if (msg->Parse(args, buf) == ERROR_OK) {
            return msg;
        }
        return nullptr;
    }

    //v1 v2c
    msg = make_shared<MessageV1>();
    ret = msg->Parse(args, buf);
    if (ret == ERROR_OK) {
        return msg;
    }
    return nullptr;
}

int getOidIndex(const shared_ptr<IMessage> &recv_msg, const shared_ptr<IOidValue> &oid_value, std::vector<int> &oid_index) {
    int var_binds_buf_size = 0;
    int curr_index = 0;
    int oid_value_size = 0;
    for (auto item : recv_msg->GetPdu().GetVarBind()) {
        curr_index = oid_value->GetOidIndex(item->oid);
        oid_value_size = oid_value->GetVarBindSize(curr_index);
        if (oid_value_size > 0) {
            var_binds_buf_size += oid_value_size;
        } else {
            var_binds_buf_size += item->tlv->ber_len();
        }
        oid_index.push_back(curr_index);
    }

    return var_binds_buf_size;
}

int getNextOidIndex(const shared_ptr<IMessage> &recv_msg, const shared_ptr<IOidValue> &oid_value, std::vector<int> &oid_index) {
    int var_binds_buf_size = 0;
    int curr_index = 0;
    int oid_value_size = 0;
    for (auto item : recv_msg->GetPdu().GetVarBind()) {
        curr_index = oid_value->GetOidNextIndex(item->oid);
        oid_value_size = oid_value->GetVarBindSize(curr_index);
        if (oid_value_size > 0) {
            var_binds_buf_size += oid_value_size;
        } else {
            var_binds_buf_size += item->tlv->ber_len();
        }
        oid_index.push_back(curr_index);
    }

    return var_binds_buf_size;
}

int getBulkOidIndex(const shared_ptr<IMessage> &recv_msg, const shared_ptr<IOidValue> &oid_value,
                    std::vector<int> &oid_index, std::vector<int> &bulk_index) {
    int var_binds_buf_size = 0;
    int curr_index = 0;
    int oid_value_size = 0;
    int curr_count = 0;
    int Nonrepeaters = recv_msg->GetPdu().ErrorStatus() < 0 ? 0 : recv_msg->GetPdu().ErrorStatus();
    int MaxRepetitions = recv_msg->GetPdu().ErrorIndex() < 0 ? 0 : recv_msg->GetPdu().ErrorIndex();

    for (auto item : recv_msg->GetPdu().GetVarBind()) {
        ++curr_count;
        curr_index = oid_value->GetOidNextIndex(item->oid);
        if (curr_count <= Nonrepeaters) {
            oid_value_size = oid_value->GetVarBindSize(curr_index);
            if (oid_value_size > 0) {
                var_binds_buf_size += oid_value_size;
            } else {
                var_binds_buf_size += item->tlv->ber_len();
            }
            oid_index.push_back(curr_index);
        } else if (curr_index >= 0) {
            for (int i = curr_index; i < (curr_index + MaxRepetitions); ++i) {
                oid_value_size = oid_value->GetVarBindSize(i);
                if (oid_value_size <= 0) {
                    continue;
                }
                var_binds_buf_size += oid_value_size;
                bulk_index.push_back(i);
            }
        }
    }

    return var_binds_buf_size;
}

int BuildResponse(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg,
                  const shared_ptr<IOidValue> &oid_value, std::vector<cbyte> &buf) {
    shared_ptr<IMessage> send_msg;
    cbyte recv_pdu = recv_msg->GetPdu().PduType();
    //1,构建响应实例并初始化
    if (recv_msg->Version() == SNMP_VERSION_1 || recv_msg->Version() == SNMP_VERSION_2C) {
        send_msg = make_shared<MessageV1>();
    } else if (recv_msg->Version() == SNMP_VERSION_3) {
        send_msg = make_shared<MessageV3>();
    } else {
        return ERROR_VERSION;
    }
    send_msg->Init(args, recv_msg);
    send_msg->GetPdu().SetPduType(TAG_SNMP_RESPONSE);
    send_msg->GetPdu().SetRequestId(recv_msg->GetPdu().RequestId());
    send_msg->SetVersion(recv_msg->Version());
    //2，检查并查找oid 索引  索引为-1代表查找不到
    std::vector<int> oid_index;
    std::vector<int> bulk_index;
    int var_binds_buf_size = 0;
    switch (recv_msg->GetPdu().PduType()) {
        case TAG_SNMP_GET:
            var_binds_buf_size = getOidIndex(recv_msg, oid_value, oid_index);
            break;
        case TAG_SNMP_GETNEXT:
            var_binds_buf_size = getNextOidIndex(recv_msg, oid_value, oid_index);
            break;
        case TAG_SNMP_GETBULK:
            var_binds_buf_size = getBulkOidIndex(recv_msg, oid_value, oid_index, bulk_index);
            break;
        case TAG_SNMP_SET:
            for (auto item : recv_msg->GetPdu().GetVarBind()) {
                var_binds_buf_size += item->tlv->ber_len();
                oid_index.push_back(-1);
            }
            break;
        default:
            return ERROR_PDU_TYPE;
    }
    //3，组包
    std::vector<cbyte> var_binds_buf; //
    ////数据包大小超过限制
    if (var_binds_buf_size > args.MessageMaxSize) {
        var_binds_buf.resize(30);
        send_msg->GetPdu().SetErrorStatus(SNMP_STATUS_TOO_BIG);
        return send_msg->Build(var_binds_buf, buf);
    }
    //oid value 为float 是小数点后位数不固定，预留空间(预计60%的测点数据类型为float)。
    //如果在数据源头限制float类型的精度可去掉
    var_binds_buf_size += (oid_index.size() + bulk_index.size()) * 10 * 0.6;
    //预留PDU头数据空间大小
    var_binds_buf_size += SNMP_PDU_HEADER_MAXSIZE;
    //申请空间
    var_binds_buf.reserve(var_binds_buf_size);
    //初始化PDU头数据
    var_binds_buf.insert(var_binds_buf.begin(), SNMP_PDU_HEADER_MAXSIZE, 0x00);
    //build var binds
    VarBind *var_bind_ptr = nullptr;
    int var_bind_len = 0;
    for (int i = 0; i < oid_index.size(); ++i) {
        if (oid_index[i] < 0) {
            var_bind_ptr = recv_msg->GetPdu().GetVarBind()[i];
            ////Varbind Tag
            var_binds_buf.push_back(TAG_SEQUENCE);
            ////Varbind Len
            var_bind_len = var_bind_ptr->oid->ber_len() + 2;
            ber_build_len(var_bind_len, var_binds_buf);
            ////Varbind Value
            //////oid tag
            var_binds_buf.push_back(TAG_OID);
            //////oid len
            ber_build_len(var_bind_ptr->oid->len, var_binds_buf);
            //////oid value
            for (int v_i = 0; v_i < var_bind_ptr->oid->len; ++v_i) {
                var_binds_buf.push_back(var_bind_ptr->oid->value[v_i]);
            }
            //////value tag len
            if (recv_pdu == TAG_SNMP_SET) {
                var_binds_buf.push_back(var_bind_ptr->value->tag);
                ber_build_len(var_bind_ptr->value->len, var_binds_buf);
                //insert ?????
                for (int vv_i = 0; vv_i < var_bind_ptr->value->len; ++vv_i) {
                    var_binds_buf.push_back(var_bind_ptr->value->value[vv_i]);
                }
            } else {
#if 0
                var_binds_buf.push_back(recv_pdu == TAG_SNMP_GETNEXT ? TAG_END_OF_MIB_VIEW : TAG_NO_SUCH_OBJECT);
                var_binds_buf.push_back(0x00);
#else //对有定义，但客观不支持的测点，上报-9999
                //////oid tag
                var_binds_buf.push_back(TAG_OCTET_STRING);
                string value = "-9999";
                //////oid len
                ber_build_len(value.size(), var_binds_buf);
                //////oid value
                var_binds_buf.insert(var_binds_buf.end(), value.begin(), value.end());
#endif
            }
        } else {
            oid_value->GetOidValue(oid_index[i], var_binds_buf);
        }
    }
    for (auto item :bulk_index) {
        oid_value->GetOidValue(item, var_binds_buf);
    }
    //build message
    return send_msg->Build(var_binds_buf, buf);
}

int BuildReport(const SNMPArguments &args, const shared_ptr<IMessage> &recv_msg, int error_code, std::vector<cbyte> &buf) {
    std::vector<cbyte> var_binds_buf;
    int var_binds_size = SNMP_PDU_HEADER_MAXSIZE;
    int oid_map_index;
    std::vector<cbyte> oid_info;

    switch (error_code) {
        case ERROR_REPORT_ENGINE_ID:
            oid_map_index = USM_STATUS_UNKNOWN_ENGINEIDS;
            break;
        case ERROR_REPORT_USER_NAME:
            oid_map_index = USM_STATS_UNKNOWN_USERNAMES;
            break;
        case ERROR_REPORT_TIME_WINDOW:
            oid_map_index = USM_STATS_NOTINTIMEWINDOWS;
            break;
        default:
            oid_map_index = SNMP_INVALID_MSGS;
    }
    if (kReportStatusOid.find(oid_map_index) == kReportStatusOid.end()) {
        return ERROR_BLD_OID;
    }
    oid_info = kReportStatusOid.find(oid_map_index)->second;
    if (oid_info.empty()) {
        return ERROR_BLD_OID;
    }

    var_binds_size += 2 + 2 + oid_info.size() + 3;
    var_binds_buf.reserve(var_binds_size);
    //初始化PDU头数据
    var_binds_buf.insert(var_binds_buf.begin(), SNMP_PDU_HEADER_MAXSIZE, 0x00);

    //var binds
    var_binds_buf.push_back(TAG_SEQUENCE);
    ber_build_len(5 + oid_info.size(), var_binds_buf);
    ////oid
    var_binds_buf.push_back(TAG_OID);
    ber_build_len(oid_info.size(), var_binds_buf);
    var_binds_buf.insert(var_binds_buf.end(), oid_info.begin(), oid_info.end());
    ////value
    var_binds_buf.push_back(TAG_COUNTER);
    var_binds_buf.push_back(0x01);
    var_binds_buf.push_back(0x01);

    ///
    shared_ptr<IMessage> send_msg = make_shared<MessageV3>();

    send_msg->Init(args, recv_msg);
    send_msg->GetPdu().SetPduType(TAG_SNMP_REPORT);
    send_msg->GetPdu().SetRequestId(recv_msg->GetPdu().RequestId());
    send_msg->SetVersion(recv_msg->Version());

    return send_msg->Build(var_binds_buf, buf);
}

int BuildGet(const SNMPArguments &args, int request_id, int var_bind_len,
             const std::vector<VarBindRequest *> &req_oid, std::vector<cbyte> &buf) {
    shared_ptr<IMessage> send_msg;
    shared_ptr<IMessage> recv_msg = nullptr;
    //1,构建响应实例并初始化
    if (args.Version == SNMP_VERSION_1 || args.Version == SNMP_VERSION_2C) {
        send_msg = make_shared<MessageV1>();
    } else if (args.Version == SNMP_VERSION_3) {
        send_msg = make_shared<MessageV3>();
    } else {
        return ERROR_VERSION;
    }
    send_msg->Init(args, recv_msg);
    send_msg->GetPdu().SetPduType(TAG_SNMP_GET);
    send_msg->GetPdu().SetRequestId(request_id);
    send_msg->SetVersion(args.Version);

    //2，组包
    int var_binds_buf_size = 0;
    std::vector<cbyte> var_binds_buf; //
    //预留PDU头数据空间大小
    var_binds_buf_size += SNMP_PDU_HEADER_MAXSIZE;

    var_binds_buf_size += var_bind_len;
    //申请空间
    var_binds_buf.reserve(var_binds_buf_size);
    //初始化PDU头数据
    var_binds_buf.insert(var_binds_buf.begin(), SNMP_PDU_HEADER_MAXSIZE, 0x00);

    for (auto &item : req_oid) {
        ////Varbind Tag
        var_binds_buf.push_back(TAG_SEQUENCE);
        ////Varbind Len
        ber_build_len(item->oid_buf.size() + 2, var_binds_buf);
        ////Varbind Value
        //////oid
        var_binds_buf.insert(var_binds_buf.end(), item->oid_buf.begin(), item->oid_buf.end());
        //////value
        var_binds_buf.push_back(TAG_NULL);
        var_binds_buf.push_back(0x00);
    }
    //build message
    return send_msg->Build(var_binds_buf, buf);
}
