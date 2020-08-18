//
// Created by zhangyongchang on 2019/11/19.
//

#ifndef XSNMP_OID_MANAGER_H
#define XSNMP_OID_MANAGER_H

#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>

#include "lib/snmp.h"

using namespace std;

struct OidInfo {
  VarBind *oid;
  std::vector<byte> value_buf;
  std::vector<byte> oid_buf;
  string resource_id;
  //boll
  int value;
};

class OidManager : public IOidValue {
public:
    OidManager();
    ~OidManager() override;

    int Update(const string &resource_id, const string &value);
    bool AddOid(const string &resource_id, const string &str_oid, byte value_tag);
    bool AddOidStatic(const string &resource_id, const string &str_oid, byte value_tag, const string &value);
    string GetResourceID(asn_ber *oid);
    void Reserve(int new_cap);
    void Sort();
    int GetOidIndex(asn_ber *oid) override;
    int GetOidNextIndex(asn_ber *oid) override;
    int GetVarBindSize(int index) override;
    int GetOidValue(int index, std::vector<byte> &buf) override;

private:
    inline void initTlv(asn_ber *tlv, byte tag);
    bool buildOid(const string &str_oid, shared_ptr<OidInfo> &oid_info);
    void splitOid(const string &str_oid, std::vector<string> &v);
    void addOidIndex(int index, asn_ber *tlv);
    int compareOid(asn_ber *oid1, asn_ber *oid2);
    void clear();
    int capacity();
    int size();

private:
    int m_iOidCount;
    mutex m_lock;
    std::vector<byte *> m_vctOidMemory;
    std::vector<shared_ptr<OidInfo>> m_vctOidInfoPtr;
    unordered_map<string, int> m_mapOid2Index;
    unordered_map<string, shared_ptr<OidInfo>> m_mapResourceId2OidInfo;
};

#endif //XSNMP_OID_MANAGER_H
