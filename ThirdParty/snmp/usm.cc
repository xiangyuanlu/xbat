//
// Created by zhangyongchang on 2019/12/3.
//
#include "usm.h"

#include <cstring>

#include <openssl/md5.h>
#include <openssl/sha.h>
#include <openssl/des.h>

void password_to_key_md5(
    u_char *password,    /* IN */
    u_int passwordlen, /* IN */
    u_char *engineID,    /* IN  - pointer to snmpEngineID  */
    u_int engineLength,/* IN  - length of snmpEngineID */
    u_char *key)         /* OUT - pointer to caller 16-octet buffer */
{
    MD5_CTX MD;
    u_char *cp, password_buf[64];
    u_long password_index = 0;
    u_long count = 0, i;

    MD5_Init(&MD);   /* initialize MD5 */

    /**********************************************/
    /* Use while loop until we've done 1 Megabyte */
    /**********************************************/
    while (count < 1048576) {
        cp = password_buf;
        for (i = 0; i < 64; i++) {
            /*************************************************/
            /* Take the next octet of the password, wrapping */
            /* to the beginning of the password as necessary.*/
            /*************************************************/
            *cp++ = password[password_index++ % passwordlen];
        }
        MD5_Update(&MD, password_buf, 64);
        count += 64;
    }
    MD5_Final(key, &MD);          /* tell MD5 we're done */

    /*****************************************************/
    /* Now localize the key with the engineID and pass   */
    /* through MD5 to produce final key                  */
    /* May want to ensure that engineLength <= 32,       */
    /* otherwise need to use a buffer larger than 64     */
    /*****************************************************/
    memcpy(password_buf, key, 16);
    memcpy(password_buf + 16, engineID, engineLength);
    memcpy(password_buf + 16 + engineLength, key, 16);

    MD5_Init(&MD);
    MD5_Update(&MD, password_buf, 32 + engineLength);
    MD5_Final(key, &MD);
    return;
}

void password_to_key_sha(
    u_char *password,    /* IN */
    u_int passwordlen, /* IN */
    u_char *engineID,    /* IN  - pointer to snmpEngineID  */
    u_int engineLength,/* IN  - length of snmpEngineID */
    u_char *key)         /* OUT - pointer to caller 20-octet buffer */
{
    SHA_CTX SH;
    u_char *cp, password_buf[72];
    u_long password_index = 0;
    u_long count = 0, i;

    SHA1_Init(&SH);   /* initialize SHA */

    /**********************************************/
    /* Use while loop until we've done 1 Megabyte */
    /**********************************************/
    while (count < 1048576) {
        cp = password_buf;
        for (i = 0; i < 64; i++) {
            /*************************************************/
            /* Take the next octet of the password, wrapping */
            /* to the beginning of the password as necessary.*/
            /*************************************************/
            *cp++ = password[password_index++ % passwordlen];
        }
        SHA1_Update(&SH, password_buf, 64);
        count += 64;
    }
    SHA1_Final(key, &SH);          /* tell SHA we're done */

    /*****************************************************/
    /* Now localize the key with the engineID and pass   */
    /* through SHA to produce final key                  */
    /* May want to ensure that engineLength <= 32,       */
    /* otherwise need to use a buffer larger than 72     */
    /*****************************************************/
    memcpy(password_buf, key, 20);
    memcpy(password_buf + 20, engineID, engineLength);
    memcpy(password_buf + 20 + engineLength, key, 20);

    SHA1_Init(&SH);
    SHA1_Update(&SH, password_buf, 40 + engineLength);
    SHA1_Final(key, &SH);
    return;
}

Usm::Usm() {

}

Usm::~Usm() {

}

bool Usm::Init(const SNMPArguments &args) {
    priv_protocol_ = args.PrivProtocol;
    auth_protocol_ = args.AuthProtocol;
    if (args.AuthProtocol == "MD5") {
        if (!args.AuthPassword.empty()) {
            auth_key_.resize(16);
            password_to_key_md5((unsigned char *) args.AuthPassword.data(), args.AuthPassword.size(),
                                (unsigned char *) args.SecurityEngineId.data(), args.SecurityEngineId.size(),
                                auth_key_.data());
        }
        if (!args.PrivPassword.empty()) {
            priv_key_.resize(16);
            password_to_key_md5((unsigned char *) args.PrivPassword.data(), args.PrivPassword.size(),
                                (unsigned char *) args.SecurityEngineId.data(), args.SecurityEngineId.size(),
                                priv_key_.data());
        }
    } else if (args.AuthProtocol == "SHA") {
        if (!args.AuthPassword.empty()) {
            auth_key_.resize(20);
            password_to_key_sha((unsigned char *) args.AuthPassword.data(), args.AuthPassword.size(),
                                (unsigned char *) args.SecurityEngineId.data(), args.SecurityEngineId.size(),
                                auth_key_.data());
        }
        if (!args.PrivPassword.empty()) {
            priv_key_.resize(20);
            password_to_key_sha((unsigned char *) args.PrivPassword.data(), args.PrivPassword.size(),
                                (unsigned char *) args.SecurityEngineId.data(), args.SecurityEngineId.size(),
                                priv_key_.data());
        }
    } else {
        return false;
    }

    return true;
}

bool Usm::CheckMac(const vector<unsigned char> &block, const vector<unsigned char> &mac) {
    return true;
}

bool Usm::CallMac(const vector<unsigned char> &block, vector<unsigned char> &mac) {
    unsigned char buf[32] = {0};
    unsigned int buf_len = sizeof(buf);
    const EVP_MD *evp_md = nullptr;
    if (auth_key_.empty() || mac.empty()) {
        return true;
    }
    if (auth_protocol_ == "MD5") {
        evp_md = EVP_md5();
    } else {
        evp_md = EVP_sha1();
    }
    HMAC(evp_md, auth_key_.data(), auth_key_.size(), block.data(), block.size(), buf, &buf_len);
    int count = mac.size() > buf_len ? buf_len : mac.size();
    for (int i = 0; i < count; ++i) {
        mac[i] = buf[i];
    }
    return true;
}

bool Usm::Encrypt(const vector<unsigned char> &block, const vector<unsigned char> &iv,
                  vector<unsigned char> &buf) {
    if (priv_key_.empty() || priv_key_.size() < 16 || iv.size() < 8) {
        return false;
    }
    DES_cblock key = {0};
    DES_cblock iv_buf = {0};

    DES_key_schedule key_schedule;
    memcpy(key, priv_key_.data(), 8);
    memcpy(iv_buf, priv_key_.data() + 8, 8);

    DES_set_key_unchecked(&key, &key_schedule);

    for (int i = 0; i < 8; ++i) {
        iv_buf[i] ^= iv[i];
    }

    DES_cbc_encrypt(block.data(), buf.data(), buf.size(), &key_schedule, &iv_buf, DES_ENCRYPT);
    return true;
}

bool Usm::Decrypt(const unsigned char *block, int block_size, const vector<unsigned char> &iv, unsigned char *buf) {
    if (priv_key_.empty() || priv_key_.size() < 16 || iv.size() < 8) {
        return false;
    }
    DES_cblock key = {0};
    DES_cblock iv_buf = {0};

    DES_key_schedule key_schedule;
    memcpy(key, priv_key_.data(), 8);
    memcpy(iv_buf, priv_key_.data() + 8, 8);

    DES_set_key_unchecked(&key, &key_schedule);

    for (int i = 0; i < 8; ++i) {
        iv_buf[i] ^= iv[i];
    }

    DES_cbc_encrypt(block, buf, block_size, &key_schedule, &iv_buf, DES_DECRYPT);
    return true;
}
