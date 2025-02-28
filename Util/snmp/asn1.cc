//
// Created by zhangyongchang on 2019/11/7.
//

#include <cstring>
#include "asn1.h"


int ber_len_len(unsigned int len) {
    if (len < 0x80) {
        return 1;
    } else if (len <= 0xFF) {
        return 2;
    } else if (len <= 0xFFFF) {
        return 3;
    }
    return 4;
}

bool ber_parse_len(const cbyte *data, int data_length, int32_t &len, cbyte &len_len) {
    len_len = 0;
    if (data_length < 1 || data == nullptr) {
        return false;
    }
    if (data[0] & 0x80) {
        len_len = (data[0] & 0x7F) + 1;    /* turn MSb off */
        if (len_len == 1) {
            len = 0;
            return false;
        }
        if (len_len > 3) {
            return false;
        }
        if (data_length < len_len) {
            return false;
        }

        len = 0;
        for (int i = 1; i < len_len; i++) {
            len <<= 8;
            len |= data[i];
        }
        return true;
    } else {                    /* short asnlength */
        len_len = 1;
        len = data[0];
        return true;
    }
}

bool ber_parse(const cbyte *data, int data_length, asn_ber &tlv) {
    if (data_length < 2 || data == nullptr)
        return false;

    // 取tag值
    tlv.tag = data[0];

    // 取len值
    if (!ber_parse_len(&data[1], data_length - 1, tlv.len, tlv.len_len)) {
//        Errorf("ber parse len failed: tag(%d) len(%d) len_len(%d)", tlv.tag, tlv.len, tlv.len_len);
        return false;
    }

    // 取value
    if (tlv.len < 0 || data_length < (1 + tlv.len_len + tlv.len)) {
        // 长度非正数，或data长度不足
//        Errorf("ber parse failed: tag(%d) len(%d) len_len(%d) data_len(%d)", tlv.tag, tlv.len, tlv.len_len, data_length);
        return false;
    }
    if (tlv.len < 1) {
        tlv.value = nullptr;
    } else {
        tlv.value = (cbyte *) (&data[1 + tlv.len_len]);
    }
    return true;
}

bool ber_parse_sequence(const cbyte *data, int data_length, asn_ber &tlv) {
    if (!ber_parse(data, data_length, tlv)) {
        return false;
    }
    return (tlv.tag == TAG_SEQUENCE);
}

bool ber_parse_int(const cbyte *data, int data_length, asn_ber &tlv, int *v) {
    unsigned int value = 0;
    if (!ber_parse(data, data_length, tlv)) {
        return false;
    }
    if (tlv.tag != TAG_INTEGER || tlv.len <= 0) {
        return false;
    }
    memset(&value, (tlv.value[0] & 0x80) ? 0xFF : 0x00, sizeof(value));
    for (int i = 0; i < tlv.len; i++) {
        value = (value << 8) | tlv.value[i];
    }
    *v = static_cast<int>(value);
    return true;
}

bool get_int_value(asn_ber &tlv, int *v) {
    unsigned int value = 0;
    if (tlv.tag != TAG_INTEGER || tlv.len <= 0 || tlv.value == nullptr) {
        return false;
    }
    memset(&value, (tlv.value[0] & 0x80) ? 0xFF : 0x00, sizeof(value));
    for (int i = 0; i < tlv.len; i++) {
        value = (value << 8) | tlv.value[i];
    }
    *v = static_cast<int>(value);
    return true;
}

bool get_unint_value(asn_ber &tlv, unsigned int *v) {
    *v = 0;
    if (tlv.len < 1 || tlv.value == nullptr) {
        return true;
    }
    for (int i = 0; i < tlv.len; i++) {
        *v = (*v << 8) | tlv.value[i];
    }
    return true;
}

bool ber_parse_string(const cbyte *data, int data_length, asn_ber &tlv) {
    if (!ber_parse(data, data_length, tlv)) {
        return false;
    }
    return (tlv.tag == TAG_OCTET_STRING);
}

bool ber_parse_oid(const cbyte *data, int data_length, asn_ber &tlv) {
    if (!ber_parse(data, data_length, tlv)) {
        return false;
    }
    return (tlv.tag == TAG_OID);
}

int ber_child_count(const cbyte *data, int data_length) {
    int count = 0;
    int rem_len = data_length;
    asn_ber tlv;
    cbyte *buf = (cbyte *) data;
    while (rem_len > 0) {
        if (!ber_parse(buf, rem_len, tlv)) {
            return -1;
        }
        count++;
        rem_len -= tlv.len + tlv.len_len + 1;
        buf = tlv.value + tlv.len;
    }
    return count;
}

bool ber_build_int(int val, asn_ber &tlv) {
    if (tlv.value == nullptr) {
        return false;
    }

    tlv.tag = TAG_INTEGER;
    tlv.len_len = 1;
    if (val < -8388608 || val > 8388607)
        tlv.len = 4;
    else if (val < -32768 || val > 32767)
        tlv.len = 3;
    else if (val < -128 || val > 127)
        tlv.len = 2;
    else
        tlv.len = 1;
    int len = tlv.len;
    int i = 0;
    while (len--) {
        tlv.value[i++] = ((unsigned int) val >> (8 * len)) & 0xFF;
    }

    return true;
}

bool ber_build_int(int val, std::vector<cbyte> &buf) {
    int len = 0;
    buf.push_back(TAG_INTEGER);
    if (val < -8388608 || val > 8388607) {
        buf.push_back(0x04);
        len = 4;
    } else if (val < -32768 || val > 32767) {
        buf.push_back(0x03);
        len = 3;
    } else if (val < -128 || val > 127) {
        buf.push_back(0x02);
        len = 2;
    } else {
        buf.push_back(0x01);
        len = 1;
    }
    while (len--) {
        buf.push_back(((unsigned int) val >> (8 * len)) & 0xFF);
    }
    return true;
}

bool ber_build_len(int len, std::vector<cbyte> &buf) {
    if (len > 0xFFFF) {
        buf.push_back(0x83);
        buf.push_back((len >> 16) & 0xFF);
        buf.push_back((len >> 8) & 0xFF);
        buf.push_back(len & 0xFF);
    } else if (len > 0xFF) {
        buf.push_back(0x82);
        buf.push_back((len >> 8) & 0xFF);
        buf.push_back(len & 0xFF);
    } else if (len > 0x7F) {
        buf.push_back(0x81);
        buf.push_back(len & 0xFF);
    } else {
        buf.push_back(len & 0xFF);
    }
    return true;
}

int ber_tag_int_size(int val) {
    int total_size = 2;

    if (val < -8388608 || val > 8388607)
        total_size += 4;
    else if (val < -32768 || val > 32767)
        total_size += 3;
    else if (val < -128 || val > 127)
        total_size += 2;
    else
        total_size += 1;

    return total_size;
}

bool ber_build_oid(const std::vector<int> &oid, asn_ber &tlv, std::vector<cbyte> &buf) {
    int oid_value_len = 1;
    cbyte oid_size[128];
    if (oid.size() < 2 || oid.size() > 128) {
        return false;
    }

    //计算len
    for (int i = 2; i < oid.size(); i++) {
        if (oid[i] >= (1 << 28)) {
            oid_size[i] = 5;
            oid_value_len += 5;
        } else if (oid[i] >= (1 << 21)) {
            oid_size[i] = 4;
            oid_value_len += 4;
        } else if (oid[i] >= (1 << 14)) {
            oid_size[i] = 3;
            oid_value_len += 3;
        } else if (oid[i] >= (1 << 7)) {
            oid_size[i] = 2;
            oid_value_len += 2;
        } else {
            oid_size[i] = 1;
            oid_value_len += 1;
        }
    }

    //tlv 赋值
    tlv.tag = TAG_OID;
    tlv.len_len = ber_len_len(oid_value_len);
    tlv.len = oid_value_len;

    ////oid buf
    buf.clear();
    buf.reserve(tlv.ber_len());

    ////tag
    buf.push_back(TAG_OID);
    ////len
    if (oid_value_len > 0xFF) {
        tlv.len_len = 3;
        buf.push_back(0x82);
        buf.push_back((oid_value_len >> 8) & 0xFF);
        buf.push_back(oid_value_len & 0xFF);
    } else if (oid_value_len > 0x7F) {
        tlv.len_len = 2;
        buf.push_back(0x81);
        buf.push_back(oid_value_len & 0xFF);
    } else {
        tlv.len_len = 1;
        buf.push_back(oid_value_len & 0x7F);
    }

    ////value
    int len = 0;
    buf.push_back(static_cast<cbyte>(oid[0] * 40 + oid[1]));
    for (int i = 2; i < oid.size(); i++) {
        len = oid_size[i];
        while (len--) {
            if (len)
                buf.push_back(static_cast<cbyte>(((oid[i] >> (7 * len)) & 0x7F) | 0x80));
            else
                buf.push_back(static_cast<cbyte>(oid[i] & 0x7F));
        }
    }
    tlv.value = &buf[tlv.len_len + 1];

    return true;
}
