//
// Created by zhangyongchang on 2019/12/3.
//

#ifndef SNMP_USM_H
#define SNMP_USM_H

#include <vector>

#include <openssl/hmac.h>

#include "types.h"


void password_to_key_md5(
  u_char *password,    /* IN */
  u_int passwordlen, /* IN */
  u_char *engineID,    /* IN  - pointer to snmpEngineID  */
  u_int engineLength,/* IN  - length of snmpEngineID */
  u_char *key);        /* OUT - pointer to caller 16-octet buffer */

void password_to_key_sha(
  u_char *password,    /* IN */
  u_int passwordlen, /* IN */
  u_char *engineID,    /* IN  - pointer to snmpEngineID  */
  u_int engineLength,/* IN  - length of snmpEngineID */
  u_char *key);

class Usm {
public:
    Usm();
    ~Usm();

    bool Init(const SNMPArguments &args);
    bool CheckMac(const std::vector<unsigned char> &block, const std::vector<unsigned char> &mac);
    bool CallMac(const std::vector<unsigned char> &block, std::vector<unsigned char> &mac);
    bool Encrypt(const std::vector<unsigned char> &block, const std::vector<unsigned char> &iv, std::vector<unsigned char> &buf);
    bool Decrypt(const unsigned char *block, int block_size, const std::vector<unsigned char> &iv, unsigned char *buf);

private:
    string auth_protocol_;
    string priv_protocol_;
    std::vector<unsigned char> auth_key_;
    std::vector<unsigned char> priv_key_;
};

class UsmHelper {
public:
    static UsmHelper &getHelper() {
        static UsmHelper helper;
        return helper;
    }

    Usm &getUsm() {
        return usm_;
    }
private:
    Usm usm_;
};

#endif //SNMP_USM_H
