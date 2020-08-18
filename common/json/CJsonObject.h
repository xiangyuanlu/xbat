/*******************************************************************************
 * Project:  neb
 * @file     CJsonObject.hpp
 * @brief    Json
 * @author   bwarliao
 * @date:    2014-7-16
 * @note
 * Modify history:
 ******************************************************************************/

#ifndef CJSONOBJECT_HPP_
#define CJSONOBJECT_HPP_

#include <stdio.h>
#include <stddef.h>
#include <malloc.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <string>
#include <map>
#include <list>
#ifdef __cplusplus
extern "C" {
#endif
#include "cJSON.h"
#ifdef __cplusplus
}
#endif

#include "../typedef.h"
#include "../file_util.h"
#include "../error_util.h"
class CJsonObject
{
public:     // method of ordinary json object or json array
    CJsonObject();
    CJsonObject(const string& strJson);
    CJsonObject(const CJsonObject* pJsonObject);
    CJsonObject(const CJsonObject& oJsonObject);
    virtual ~CJsonObject();

    CJsonObject& operator=(const CJsonObject& oJsonObject);
    bool operator==(const CJsonObject& oJsonObject) const;
    bool Parse(const string& strJson);
    bool BindFile(const string &filePath);
    bool SaveFile(const string &filePath);
    void Clear();
    bool IsEmpty() const;
    bool IsArray() const;
    string ToString() const;
    string ToFormattedString() const;
    const string& GetErrMsg() const
    {
        return(m_strErrMsg);
    }

public:     // method of ordinary json object
    bool AddEmptySubObject(const string& strKey);
    bool AddEmptySubArray(const string& strKey);
    bool GetKey(string& strKey);
    std::list<string> GetKeyList();
    void ResetTraversing();
    CJsonObject& operator[](const string& strKey);
    string operator()(const string& strKey) const;
    bool Get(const string& strKey, CJsonObject& oJsonObject) const;
    bool Get(const string& strKey, string& strValue) const;
    bool Get(const string& strKey, int32& iValue) const;
    bool Get(const string& strKey, uint32& uiValue) const;
    bool Get(const string& strKey, int64& llValue) const;
    bool Get(const string& strKey, uint64& ullValue) const;
    bool Get(const string& strKey, bool& bValue) const;
    bool Get(const string& strKey, float& fValue) const;
    bool Get(const string& strKey, double& dValue) const;
    bool IsNull(const string& strKey) const;
    bool Add(const string& strKey, const CJsonObject& oJsonObject);
    bool Add(const string& strKey, const string& strValue);
    bool Add(const string& strKey, int32 iValue);
    bool Add(const string& strKey, uint32 uiValue);
    bool Add(const string& strKey, int64 llValue);
    bool Add(const string& strKey, uint64 ullValue);
    bool Add(const string& strKey, bool bValue, bool bValueAgain);
    bool Add(const string& strKey, float fValue);
    bool Add(const string& strKey, double dValue);
    bool AddNull(const string& strKey);    // add null like this:   "key":null
    bool Delete(const string& strKey);

    bool Replace(const string& strKey, const CJsonObject& oJsonObject);
    bool Replace(const string& strKey, const string& strValue);
    bool Replace(const string& strKey, int32 iValue);
    bool Replace(const string& strKey, uint32 uiValue);
    bool Replace(const string& strKey, int64 llValue);
    bool Replace(const string& strKey, uint64 ullValue);
    bool Replace(const string& strKey, bool bValue, bool bValueAgain);
    bool Replace(const string& strKey, float fValue);
    bool Replace(const string& strKey, double dValue);
    bool ReplaceWithNull(const string& strKey);    // replace value with null

    //若不存在，则调用Add，否则调用Replace
    bool Set(const string& strKey, const CJsonObject& oJsonObject);
    bool Set(const string& strKey, const string& strValue);
    bool Set(const string& strKey, int32 iValue);
    bool Set(const string& strKey, uint32 uiValue);
    bool Set(const string& strKey, int64 llValue);
    bool Set(const string& strKey, uint64 ullValue);
    bool Set(const string& strKey, float fValue);
    bool Set(const string& strKey, double dValue);
    bool SetWithNull(const string& strKey);    // replace value with null

public:     // method of json array
    int GetArraySize();
    CJsonObject& operator[](unsigned int uiWhich);
    string operator()(unsigned int uiWhich) const;
    bool Get(int iWhich, CJsonObject& oJsonObject) const;
    bool Get(int iWhich, string& strValue) const;
    bool Get(int iWhich, int32& iValue) const;
    bool Get(int iWhich, uint32& uiValue) const;
    bool Get(int iWhich, int64& llValue) const;
    bool Get(int iWhich, uint64& ullValue) const;
    bool Get(int iWhich, bool& bValue) const;
    bool Get(int iWhich, float& fValue) const;
    bool Get(int iWhich, double& dValue) const;
    bool IsNull(int iWhich) const;
    bool Add(const CJsonObject& oJsonObject);
    bool Add(const string& strValue);
    bool Add(int32 iValue);
    bool Add(uint32 uiValue);
    bool Add(int64 llValue);
    bool Add(uint64 ullValue);
    bool Add(int iAnywhere, bool bValue);
    bool Add(float fValue);
    bool Add(double dValue);
    bool AddNull();   // add a null value
    bool AddAsFirst(const CJsonObject& oJsonObject);
    bool AddAsFirst(const string& strValue);
    bool AddAsFirst(int32 iValue);
    bool AddAsFirst(uint32 uiValue);
    bool AddAsFirst(int64 llValue);
    bool AddAsFirst(uint64 ullValue);
    bool AddAsFirst(int iAnywhere, bool bValue);
    bool AddAsFirst(float fValue);
    bool AddAsFirst(double dValue);
    bool AddNullAsFirst();     // add a null value
    bool Delete(int iWhich);
    bool Replace(int iWhich, const CJsonObject& oJsonObject);
    bool Replace(int iWhich, const string& strValue);
    bool Replace(int iWhich, int32 iValue);
    bool Replace(int iWhich, uint32 uiValue);
    bool Replace(int iWhich, int64 llValue);
    bool Replace(int iWhich, uint64 ullValue);
    bool Replace(int iWhich, bool bValue, bool bValueAgain);
    bool Replace(int iWhich, float fValue);
    bool Replace(int iWhich, double dValue);
    bool ReplaceWithNull(int iWhich);      // replace with a null value

    //result
    void SetSucceed();
    void SetSucceedWithData(const string &key, const CJsonObject &dataObj);
    void SetFail(int err = ERROR_UNKNOWN, const string &errMsg = "");
    void SetFail(const string &err, const string &errMsg);
    void SetFailWithData(const string &key, const CJsonObject &dataObj, int err = ERROR_UNKNOWN);

private:
    CJsonObject(cJSON* pJsonData);
private:
    cJSON* m_pJsonData;
    cJSON* m_pExternJsonDataRef;
    string m_strErrMsg;
    std::map<unsigned int, CJsonObject*> m_mapJsonArrayRef;
    std::map<string, CJsonObject*> m_mapJsonObjectRef;
    std::list<string> m_listKeys;
    std::list<string>::const_iterator m_itKey;
};

#endif /* CJSONHELPER_HPP_ */
