//
// Created by zhangyongchang on 2019/11/7.
//

#ifndef SNMP_ASN1_H
#define SNMP_ASN1_H

#include <cstdint>
#include <vector>
#include "lib/log/log.h"

using namespace xbrother;
using namespace std;

#define TAG_BOOLEAN             0x01
#define TAG_INTEGER             0x02
#define TAG_BIT_STRING          0x03
#define TAG_OCTET_STRING        0x04
#define TAG_NULL                0x05
#define TAG_OID                 0x06
#define TAG_SEQUENCE            0x30

typedef unsigned char byte;

struct asn_ber {
  byte tag;  //
  byte len_len; //长度域的字节数
  int len;
  byte *value;

  asn_ber() :
    tag(0x00),
    len_len(0x01),
    len(0),
    value(nullptr) {

  };

  int ber_len() {
    return 1 + len_len + len;
  }
};

bool ber_parse_len(const byte *data, int data_length, int32_t &len, byte &len_len);

bool ber_parse(const byte *data, int data_length, asn_ber &tlv);

bool ber_parse_sequence(const byte *data, int data_length, asn_ber &tlv);

bool ber_parse_int(const byte *data, int data_length, asn_ber &tlv, int *v);

bool ber_parse_string(const byte *data, int data_length, asn_ber &tlv);

bool ber_parse_oid(const byte *data, int data_length, asn_ber &tlv);

int ber_child_count(const byte *data, int data_length);

int ber_len_len(unsigned int len);

int ber_tag_int_size(int val);

bool ber_build_int(int val, asn_ber &tlv);

bool ber_build_int(int val, std::vector<byte> &buf);

bool ber_build_len(int len, std::vector<byte> &buf);

bool ber_build_oid(const std::vector<int> &oid, asn_ber &tlv, std::vector<byte> &buf);

bool get_int_value(asn_ber &tlv, int *v);

bool get_unint_value(asn_ber &tlv, unsigned int *v);

#endif //SNMP_ASN1_H
