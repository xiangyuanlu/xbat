#include "oid_manager.h"

#include <algorithm>
#include <spdlog/spdlog.h>

namespace Xbat {
namespace XNorth {

OidManager::OidManager() :
        m_iOidCount(0) {
}

OidManager::~OidManager() {
    clear();
}

int OidManager::Update(const string &resource_id, const string &value) {
    if (m_mapResourceId2OidInfo.find(resource_id) == m_mapResourceId2OidInfo.end()) {
        //Errorf("Update fail ,not found: %s", resource_id.c_str());
        return -1;
    }
    auto oid_info = m_mapResourceId2OidInfo[resource_id];
    cbyte tag = oid_info->oid->value->tag;
    if (tag == TAG_INTEGER) {
        int val = atoi(value.data());
        ber_build_int(val, *oid_info->oid->value);
    } else if (tag == TAG_OCTET_STRING) {
        if (value.size() > 1024 * 1024) {
            return -1;
        }
        oid_info->oid->value->len_len = ber_len_len(value.size());
        oid_info->oid->value->len = value.size();
        if (value.size() > oid_info->value_buf.capacity()) {
            oid_info->value_buf.reserve(value.size());
        }
        oid_info->value_buf.clear();
        oid_info->value_buf.insert(oid_info->value_buf.begin(), value.begin(), value.end());
    }
    return 0;
}

bool OidManager::AddOid(const string &resource_id, const string &str_oid, cbyte value_tag) {
    if (m_mapResourceId2OidInfo.find(resource_id) != m_mapResourceId2OidInfo.end() ||
        m_iOidCount >= m_vctOidInfoPtr.size()) {
        return false;
    }
    if (value_tag < TAG_BOOLEAN || value_tag > TAG_NULL) {
        return false;
    }

    auto oid_info = m_vctOidInfoPtr[m_iOidCount++];
    oid_info->resource_id = resource_id;
    m_mapResourceId2OidInfo[resource_id] = oid_info;
    oid_info->oid->value->tag = value_tag;
    oid_info->oid->value->len = 0;
    if (value_tag == TAG_INTEGER) {
        int val = 0;
        oid_info->value_buf.assign(4, 0x00);
        oid_info->oid->value->value = oid_info->value_buf.data();
        ber_build_int(val, *(oid_info->oid->value));
    } else if (value_tag == TAG_OCTET_STRING) {
        string value = "-99999";//默认初始值，腾讯mib规范

//        std::vector<string> s = SplitString(resource_id, "_");
//        if (s.size() == 0) {
//            SPDLOG_ERROR("AddOid fail: {0}", resource_id.c_str());
//            return false;
//        }
//        E_RESOURCE_BAT_TYPE batType = (E_RESOURCE_BAT_TYPE) DecStringToInt(s[0]);
//        if (batType >= Res_Group_ChargeCurrentH && batType <= Res_Group_ResistanceUneven) {
//            //value = "-99997";//不支持测点的值，腾讯mib规范
//            value = "-99999";//不支持测点的值，腾讯mib规范
//        }

        oid_info->oid->value->len_len = ber_len_len(value.size());
        oid_info->oid->value->len = value.size();
        if (value.size() > oid_info->value_buf.capacity()) {
            oid_info->value_buf.reserve(value.size());
        }
        oid_info->value_buf.clear();
        oid_info->value_buf.insert(oid_info->value_buf.begin(), value.begin(), value.end());
    }

    return buildOid(str_oid, oid_info);
}

bool OidManager::AddOidStatic(const string &resource_id, const string &str_oid, cbyte value_tag, const string &value) {
    if (m_mapResourceId2OidInfo.find(resource_id) != m_mapResourceId2OidInfo.end() ||
        m_iOidCount >= m_vctOidInfoPtr.size()) {
        return false;
    }
    if (value_tag < TAG_BOOLEAN || value_tag > TAG_NULL) {
        return false;
    }

    auto oid_info = m_vctOidInfoPtr[m_iOidCount++];
    oid_info->resource_id = resource_id;
    m_mapResourceId2OidInfo[resource_id] = oid_info;
    oid_info->oid->value->tag = value_tag;
    //oid_info->oid->value->len = value.size();
    buildOid(str_oid, oid_info);

    if (value_tag == TAG_INTEGER) {
        int val = atoi(value.data());
        oid_info->value_buf.assign(4, 0x00);
        oid_info->oid->value->value = oid_info->value_buf.data();

        ber_build_int(val, *(oid_info->oid->value));
    } else if (value_tag == TAG_OCTET_STRING) {
        if (value.size() > 1024 * 1024) {
            return false;
        }
        oid_info->oid->value->len_len = ber_len_len(value.size());
        oid_info->oid->value->len = value.size();
        if (value.size() > oid_info->value_buf.capacity()) {
            oid_info->value_buf.reserve(value.size());
        }
        oid_info->value_buf.clear();
        oid_info->value_buf.insert(oid_info->value_buf.begin(), value.begin(), value.end());
    }

    return true;
}

void OidManager::Reserve(int new_cap) {
    shared_ptr <OidInfo> oid_info;
    cbyte *p = nullptr;
    int count = new_cap - m_vctOidInfoPtr.size();
    int var_bind_size = sizeof(VarBind);
    int asn_ber_size = sizeof(asn_ber);
    int offset_size = var_bind_size + asn_ber_size * 3;
    int memory_size = (count + 1) * offset_size;

    if (count <= 0) {
        return;
    }
    m_vctOidInfoPtr.reserve(new_cap);
    p = new cbyte[memory_size];
    m_vctOidMemory.push_back(p);
    for (int i = 0; i < count; ++i) {
        oid_info = make_shared<OidInfo>();
        oid_info->oid = (VarBind * )(p);
        oid_info->oid->tlv = (asn_ber * )(p + var_bind_size);
        oid_info->oid->oid = (asn_ber * )(p + var_bind_size + asn_ber_size);
        oid_info->oid->value = (asn_ber * )(p + var_bind_size + 2 * asn_ber_size);
        initTlv(oid_info->oid->tlv, TAG_SEQUENCE);
        initTlv(oid_info->oid->oid, TAG_OID);
        initTlv(oid_info->oid->value, TAG_NULL);
        m_vctOidInfoPtr.push_back(oid_info);
        p += offset_size;
    }
}

void OidManager::clear() {
    m_mapResourceId2OidInfo.clear();
    m_vctOidInfoPtr.clear();
    for (auto p:m_vctOidMemory) {
        if (p) {
            delete[]p;
            p = nullptr;
        }
    }
    m_vctOidMemory.clear();
}

int OidManager::capacity() {
    return m_vctOidInfoPtr.size();
}

int OidManager::size() {
    return m_iOidCount;
}

string OidManager::GetResourceID(asn_ber *oid) {
    int index = GetOidIndex(oid);
    if (index < 0) {
        return string();
    }
    return m_vctOidInfoPtr[index]->resource_id;
}

int OidManager::GetOidIndex(asn_ber *oid) {
    string str_hex;
    for (int i = 0; i < oid->len; ++i) {
        str_hex.push_back(kHexTable[(oid->value[i] >> 4) & 0x0F]);
        str_hex.push_back(kHexTable[oid->value[i] & 0x0F]);
    }
    if (m_mapOid2Index.find(str_hex) != m_mapOid2Index.end()) {
        return m_mapOid2Index[str_hex];
    }
    return -1;
}

int OidManager::GetOidNextIndex(asn_ber *oid) {
    if (m_vctOidInfoPtr.empty()) {
        return -1;
    }
    //二分法 TODO
    int index = -1;
    int left = 0;
    int right = m_vctOidInfoPtr.size() - 1;
    int n;
    int res = 0;
    while (true) {
        n = (right - left) / 2 + left;
        res = compareOid(m_vctOidInfoPtr[n]->oid->oid, oid);
        if (res == 0) {
            index = n + 1;
            break;
        } else if (res < 0) {
            if (left == right) {
                index = n + 1;
                break;
            }
            left = n + 1;
        } else {
            if (left == right) {
                index = n;
                break;
            }
            right = n;
        }
    }

    return index >= m_vctOidInfoPtr.size() ? -1 : index;
}

int OidManager::GetVarBindSize(int index) {
    if (index < 0 || index >= m_vctOidInfoPtr.size()) {
        return 0;
    }
    int total = m_vctOidInfoPtr[index]->oid->value->ber_len() + m_vctOidInfoPtr[index]->oid_buf.size();
    return total + ber_len_len(total) + 1;
}

int OidManager::GetOidValue(int index, std::vector<cbyte> &buf) {
    //更新系统时间戳
    time_t now_time = time(NULL);
    time_t gm_time = now_time;
    tm *tm_local = localtime(&now_time);
    char tempTime[30] = {0};
    sprintf(tempTime, "%d%02d%02dT%02d%02d%02d", tm_local->tm_year + 1900, tm_local->tm_mon + 1, tm_local->tm_mday,
            tm_local->tm_hour, tm_local->tm_min, tm_local->tm_sec);

    now_time = mktime(tm_local);
    tm *tm_utc = gmtime(&gm_time);
    gm_time = mktime(tm_utc);
    int timezone = (now_time - gm_time) / 3600;
    char tempZ[5] = {0};
    if (timezone >= 0) {
        sprintf(tempZ, "+%02d", timezone);
    } else {
        sprintf(tempZ, "-%02d", 0 - timezone);
    }
    string tStr = tempTime;
    tStr += tempZ;
    Update("S_10", tStr);

    int var_bind_len;
    VarBind *var_bind_ptr = nullptr;
    if (index < 0 || index >= m_vctOidInfoPtr.size()) {
        SPDLOG_ERROR("GetOidValue, index illegal({0})", index);
        return ERROR_BLD_OID;
    }
    lock_guard <mutex> lock(m_lock);

    /*------------Get bat data start------------*/
    //  string resource_id = m_vctOidInfoPtr[index]->resource_id;
    // string value;
    // BatManager::Inst()->GetGroupValueByResourceId(resource_id, value);
    /*------------Get bat data end------------*/

    var_bind_ptr = m_vctOidInfoPtr[index]->oid;
    var_bind_len = m_vctOidInfoPtr[index]->oid_buf.size() + var_bind_ptr->value->ber_len();
    //Varbind Tag
    buf.push_back(TAG_SEQUENCE);
    //Varbind Len
    ber_build_len(var_bind_len, buf);
    //Varbind Value
    ////oid
    buf.insert(buf.end(), m_vctOidInfoPtr[index]->oid_buf.begin(), m_vctOidInfoPtr[index]->oid_buf.end());
    ////value
    if (var_bind_ptr->value->len == 0) {
        buf.push_back(TAG_NO_SUCH_INSTANCE);
        buf.push_back(0x00);
        SPDLOG_ERROR("GetOidValue, value len(0)");
        return ERROR_OK;
    }
    ////value tag
    buf.push_back(var_bind_ptr->value->tag);
    ////value len
    ber_build_len(var_bind_ptr->value->len, buf);
    ////value value
    buf.insert(buf.end(), m_vctOidInfoPtr[index]->value_buf.begin(),
               m_vctOidInfoPtr[index]->value_buf.begin() + var_bind_ptr->value->len);
    return ERROR_OK;
}

void OidManager::initTlv(asn_ber *tlv, cbyte tag) {
    tlv->tag = tag;
    tlv->len = 0;
    tlv->len_len = 1;
    tlv->value = nullptr;
}

void OidManager::Sort() {
    int sort_count = 0;
    sort(m_vctOidInfoPtr.begin(), m_vctOidInfoPtr.end(),
         [&sort_count](const shared_ptr <OidInfo> &a, const shared_ptr <OidInfo> &b) {
             sort_count += 1;
             int count = a->oid->oid->len > b->oid->oid->len ? b->oid->oid->len : a->oid->oid->len;
             for (int i = 0; i < count; i++) {
                 if (a->oid->oid->value[i] == b->oid->oid->value[i]) {
                     continue;
                 }
                 return a->oid->oid->value[i] < b->oid->oid->value[i];
             }
             return a->oid->oid->len < b->oid->oid->len;
         });

    for (int i = 0; i < m_vctOidInfoPtr.size() ; ++i) {
        addOidIndex(i, m_vctOidInfoPtr[i]->oid->oid);
    }
}

bool OidManager::buildOid(const string &str_oid, shared_ptr <OidInfo> &oid_info) {
    int oid_size = 0;
    int start_pos = 0;
    int oid_value_len = 0;
    cbyte objid_size[128];
    std::vector<string> oid_split;
    std::vector<int> oid_int;
    splitOid(str_oid, oid_split);
    oid_size = oid_split.size();
    if (oid_size < 2) {
        return false;
    }
    if (oid_split[0].empty()) {
        --oid_size;
        start_pos = 1;
    }
    if (oid_size < 2 || oid_size > 128) {
        return false;
    }
    oid_int.reserve(oid_size);
    try {
        for (int i = start_pos; i < oid_split.size(); ++i) {
            oid_int.push_back(stoi(oid_split[i]));
        }
    } catch (...) {
        return false;
    }
    if (oid_int[0] > 2 || oid_int[1] >= 40) {
        return false;
    }

    oid_value_len = 1;
    for (int i = 2; i < oid_size; i++) {
        if (oid_int[i] >= (1 << 28)) {
            objid_size[i] = 5;
            oid_value_len += 5;
        } else if (oid_int[i] >= (1 << 21)) {
            objid_size[i] = 4;
            oid_value_len += 4;
        } else if (oid_int[i] >= (1 << 14)) {
            objid_size[i] = 3;
            oid_value_len += 3;
        } else if (oid_int[i] >= (1 << 7)) {
            objid_size[i] = 2;
            oid_value_len += 2;
        } else {
            objid_size[i] = 1;
            oid_value_len += 1;
        }
    }
    asn_ber *oid_tlv = oid_info->oid->oid;
    oid_tlv->tag = TAG_OID;
    oid_tlv->len_len = ber_len_len(oid_value_len);
    oid_tlv->len = oid_value_len;
    oid_info->oid_buf.reserve(oid_tlv->len_len + oid_value_len + 1);

    oid_info->oid_buf.push_back(TAG_OID);
    if (oid_value_len > 0xFF) {
        oid_tlv->len_len = 3;
        oid_info->oid_buf.push_back(0x82);
        oid_info->oid_buf.push_back((oid_value_len >> 8) & 0xFF);
        oid_info->oid_buf.push_back(oid_value_len & 0xFF);
    } else if (oid_value_len > 0x7F) {
        oid_tlv->len_len = 2;
        oid_info->oid_buf.push_back(0x81);
        oid_info->oid_buf.push_back(oid_value_len & 0xFF);
    } else {
        oid_tlv->len_len = 1;
        oid_info->oid_buf.push_back(oid_value_len & 0x7F);
    }

    int len = 0;
    oid_info->oid_buf.push_back(static_cast<cbyte>(oid_int[0] * 40 + oid_int[1]));
    for (int i = 2; i < oid_size; i++) {
        len = objid_size[i];
        while (len--) {
            if (len)
                oid_info->oid_buf.push_back(static_cast<cbyte>(((oid_int[i] >> (7 * len)) & 0x7F) | 0x80));
            else
                oid_info->oid_buf.push_back(static_cast<cbyte>(oid_int[i] & 0x7F));
        }
    }
    oid_tlv->value = &oid_info->oid_buf[oid_tlv->len_len + 1];

    return true;
}

void OidManager::splitOid(const string &str_oid, std::vector<string> &v) {
    string::size_type pos1, pos2;
    size_t len = str_oid.length();
    pos2 = str_oid.find('.');
    if (string::npos == pos2) {
        v.push_back(str_oid);
        return;
    }
    pos1 = 0;
    while (string::npos != pos2) {
        v.emplace_back(str_oid.substr(pos1, pos2 - pos1));
        pos1 = pos2 + 1;
        pos2 = str_oid.find('.', pos1);
    }
    if (pos1 != len) {
        v.emplace_back(str_oid.substr(pos1));
    }
}

void OidManager::addOidIndex(int index, asn_ber *tlv) {
    string str_hex;
    for (int i = 0; i < tlv->len; ++i) {
        str_hex.push_back(kHexTable[(tlv->value[i] >> 4) & 0x0F]);
        str_hex.push_back(kHexTable[tlv->value[i] & 0x0F]);
    }
    m_mapOid2Index[str_hex] = index;
}

int OidManager::compareOid(asn_ber *oid1, asn_ber *oid2) {
    int count = oid1->len > oid2->len ? oid2->len : oid1->len;
    for (int i = 0; i < count; i++) {
        if (oid1->value[i] == oid2->value[i]) {
            continue;
        }
        return oid1->value[i] > oid2->value[i] ? 1 : -1;
    }
    if (oid1->len == oid2->len) {
        return 0;
    }
    return oid1->len > oid2->len ? 1 : -1;
}

}

}