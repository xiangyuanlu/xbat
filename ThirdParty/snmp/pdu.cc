//
// Created by zhangyongchang on 2019/11/11.
//

#include "pdu.h"
#include "lib/log/log.h"
#include "string.h"
#include "tlv_pool.h"

PduV1::PduV1() :
  type_(0xFF),
  request_id_(0),
  error_status_(0),
  error_index_(0),
  id_tlv_(nullptr),
  status_tlv_(nullptr),
  index_tlv_(nullptr),
  var_binds_tlv_(nullptr),
  pdu_ptr_(nullptr),
  var_binds_buf_(nullptr) {

}

PduV1::~PduV1() {
  if (id_tlv_ != nullptr) {
    TlvPoolHelper::getHelper().getPool().release(id_tlv_);
  }
  if (status_tlv_ != nullptr) {
    TlvPoolHelper::getHelper().getPool().release(status_tlv_);
  }
  if (index_tlv_ != nullptr) {
    TlvPoolHelper::getHelper().getPool().release(index_tlv_);
  }
  if (var_binds_tlv_ != nullptr) {
    TlvPoolHelper::getHelper().getPool().release(var_binds_tlv_);
  }
  for (auto i:var_binds_) {
    TlvPoolHelper::getHelper().getPool().release(i->tlv);
    TlvPoolHelper::getHelper().getPool().release(i->oid);
    TlvPoolHelper::getHelper().getPool().release(i->value);
  }
  var_binds_.clear();
  if (var_binds_buf_) {
    delete[]var_binds_buf_;
    var_binds_buf_ = nullptr;
  }
}

byte PduV1::PduType() {
  return type_;
}

void PduV1::SetPduType(byte t) {
  type_ = t;
  if (pdu_ptr_) {
    pdu_ptr_[0] = t;
  }
}

int PduV1::RequestId() {
  return request_id_;
}

void PduV1::SetRequestId(int id) {
  request_id_ = id;
}

int PduV1::ErrorStatus() {
  return error_status_;
}

void PduV1::SetErrorStatus(int err_status) {
  error_status_ = err_status;
}

int PduV1::ErrorIndex() {
  return error_index_;
}

void PduV1::SetErrorIndex(int err_index) {
  error_index_ = err_index;
}

void PduV1::SetNonrepeaters(int v) {
  error_status_ = v;
}

void PduV1::SetMaxRepetitions(int v) {
  error_index_ = v;
}

vector<VarBind *> &PduV1::GetVarBind() {
  return var_binds_;
}

int PduV1::Parse(const asn_ber &tlv) {
  int rem_len = tlv.len;
  type_ = tlv.tag;
  if (!preParse()) {
    return ERROR_PDU_PARSE;
  }
  //request id
  if (!ber_parse_int(tlv.value, tlv.len, *id_tlv_, &request_id_)) {
    return ERROR_BER_PARSE;
  }
  //error-status
  rem_len -= id_tlv_->ber_len();
  if (!ber_parse_int(id_tlv_->value + id_tlv_->len, rem_len, *status_tlv_, &error_status_)) {
    return ERROR_BER_PARSE;
  }
  //error-index
  rem_len -= status_tlv_->ber_len();
  if (!ber_parse_int(status_tlv_->value + status_tlv_->len, rem_len, *index_tlv_, &error_index_)) {
    return ERROR_BER_PARSE;
  }
  //varbinds
  rem_len -= index_tlv_->ber_len();
  if (!ber_parse_sequence(index_tlv_->value + index_tlv_->len, rem_len, *var_binds_tlv_)) {
    return ERROR_BER_PARSE;
  }
  if (var_binds_tlv_->len < 1) {
    return ERROR_OK;
  }
  ////获取个数
  int varbind_count = ber_child_count(var_binds_tlv_->value, var_binds_tlv_->len);
  if ((varbind_count < 0) || (!createVarBinds(varbind_count))) {
    return ERROR_PDU_PARSE;
  }
  byte *buf = var_binds_tlv_->value;
  rem_len = var_binds_tlv_->len;

  for (int i = 0; i < varbind_count; i++) {
    if (!ber_parse(buf, rem_len, *var_binds_[i]->tlv)) {
      return ERROR_BER_PARSE;
    }
    if (!ber_parse_oid(var_binds_[i]->tlv->value, var_binds_[i]->tlv->len, *var_binds_[i]->oid)) {
      return ERROR_BER_PARSE;
    }
    if (!ber_parse(var_binds_[i]->oid->value + var_binds_[i]->oid->len,
                   var_binds_[i]->tlv->len - var_binds_[i]->oid->ber_len(),
                   *var_binds_[i]->value)) {
      return ERROR_BER_PARSE;
    }
    buf = var_binds_[i]->tlv->value + var_binds_[i]->tlv->len;
    rem_len -= var_binds_[i]->tlv->ber_len();
  }
  pdu_ptr_ = tlv.value - tlv.len_len - 1;
  return ERROR_OK;
}

bool PduV1::preParse() {
  if (id_tlv_ == nullptr) {
    id_tlv_ = TlvPoolHelper::getHelper().getPool().get();
  }
  if (status_tlv_ == nullptr) {
    status_tlv_ = TlvPoolHelper::getHelper().getPool().get();
  }
  if (index_tlv_ == nullptr) {
    index_tlv_ = TlvPoolHelper::getHelper().getPool().get();
  }
  if (var_binds_tlv_ == nullptr) {
    var_binds_tlv_ = TlvPoolHelper::getHelper().getPool().get();
  }
  return true;
}

bool PduV1::createVarBinds(int count) {
  VarBind *var_bind_p = nullptr;
  int var_bind_size = sizeof(VarBind);
  var_binds_.reserve(count);
  var_binds_buf_ = new byte[count * var_bind_size];

  for (int i = 0; i < count; i++) {
    var_bind_p = (VarBind * )(var_binds_buf_ + i * var_bind_size);
    var_bind_p->tlv = TlvPoolHelper::getHelper().getPool().get();
    var_bind_p->oid = TlvPoolHelper::getHelper().getPool().get();
    var_bind_p->value = TlvPoolHelper::getHelper().getPool().get();
    var_binds_.push_back(var_bind_p);
  }
  return true;
}

int PduV1::Build(vector<byte> &varbinds, int &pos) {
  int tag_len = varbinds.size() - SNMP_PDU_HEADER_MAXSIZE;

  vector<byte> tmp_buf;
  pos = SNMP_PDU_HEADER_MAXSIZE;
  int i;
  tmp_buf.reserve(8);

  //var bind list
  if (tag_len < 0) {
    return ERROR_BLD_PDU;
  }
  ber_build_len(tag_len, tmp_buf);
  pos -= tmp_buf.size();
  if (pos < 1) {
    return ERROR_BLD_PDU;
  }
  for (i = 0; i < tmp_buf.size(); ++i) {
    varbinds[i + pos] = tmp_buf[i];
  }
  varbinds[--pos] = TAG_SEQUENCE;

  // error_index_, error_status_, request_id_
  tmp_buf.clear();
  tmp_buf.insert(tmp_buf.begin(), 8, 0x00);
  asn_ber tlv;
  int int_value[3] = {error_index_, error_status_, request_id_};
  for (int j = 0; j < 3; ++j) {
    tlv.value = tmp_buf.data();
    ber_build_int(int_value[j], tlv);
    pos -= tlv.len;
    if (pos < 2) {
      return ERROR_BLD_PDU;
    }
    for (i = 0; i < tlv.len; ++i) {
      varbinds[i + pos] = tlv.value[i];
    }
    varbinds[--pos] = tlv.len;
    varbinds[--pos] = TAG_INTEGER;
  }
  // pud tag
  tmp_buf.clear();
  tag_len = varbinds.size() - pos;
  ber_build_len(tag_len, tmp_buf);
  pos -= tmp_buf.size();
  if (pos < 1) {
    return ERROR_BLD_PDU;
  }
  for (i = 0; i < tmp_buf.size(); ++i) {
    varbinds[i + pos] = tmp_buf[i];
  }
  varbinds[--pos] = type_;

  return ERROR_OK;
}

ScopedPdu::ScopedPdu() {

}

ScopedPdu::~ScopedPdu() {

}

byte ScopedPdu::PduType() {
  return 0;
}

int ScopedPdu::RequestId() {
  return 0;
}

void ScopedPdu::SetRequestId(int id) {

}

int ScopedPdu::ErrorStatus() {
  return 0;
}

void ScopedPdu::SetErrorStatus(int err_status) {

}

int ScopedPdu::ErrorIndex() {
  return 0;
}

void ScopedPdu::SetErrorIndex(int err_index) {

}

void ScopedPdu::SetNonrepeaters(int v) {

}

void ScopedPdu::SetMaxRepetitions(int v) {

}

void ScopedPdu::AppendVarBind(shared_ptr<VarBind> &oid) {

}


