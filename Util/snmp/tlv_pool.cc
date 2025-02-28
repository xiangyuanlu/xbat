//
// Created by zhangyongchang on 2019/11/18.
//

#include "tlv_pool.h"

TlvPool::TlvPool(int initSize) : tlv_count_(0) {
    int block_count = 20000 / (BYTE_BLOCK_RESERVE / sizeof(asn_ber)) + 1;
    tlv_list_.reserve(initSize);
    byte_block_.reserve(block_count);
}

TlvPool::~TlvPool() {
    clear();
}

asn_ber *TlvPool::get() {
    lock_guard<mutex> lock(m_lock);
    if (tlv_list_.empty()) {
        reserve();
    }
    auto tlv = tlv_list_.back();
    tlv_list_.pop_back();
    tlv->tag = 0x00;
    tlv->len_len = 0;
    tlv->len = 0;
    return tlv;
}

void TlvPool::release(asn_ber *tlv) {
    if (tlv == nullptr) {
        return;
    }
    lock_guard<mutex> lock(m_lock);
    tlv_list_.push_back(tlv);
}

void TlvPool::reserve() {
    int tlv_size = sizeof(asn_ber);
    int count = BYTE_BLOCK_RESERVE / tlv_size;
    cbyte *buf = new cbyte[BYTE_BLOCK_RESERVE];
    byte_block_.push_back(buf);
    tlv_count_ += count;
    if (tlv_count_ > tlv_list_.capacity()) {
        tlv_list_.reserve(tlv_list_.capacity() + count * 2);
    }

    for (int i = 0; i < count; i++) {
        tlv_list_.push_back((asn_ber *) (buf + i * tlv_size));
    }
}

void TlvPool::clear() {
    tlv_list_.clear();
    for (auto i = byte_block_.begin(); i != byte_block_.end(); ++i) {
        delete[]*i;
    }
    byte_block_.clear();
}
