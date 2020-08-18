#ifndef XBAT_MULTIPART_PARSER_H
#define XBAT_MULTIPART_PARSER_H
#include "../../common/typedef.h"
#include "../../common/string_util.h"

using namespace std;

enum PartType {
    Part_File,
    Part_Index,
    Part_Filename,
    Part_End,
    Part_VOL_STD,
    Part_I_LOAD,
    Part_SOC_PARAM,
    Part_None,
};

class PartParser {
public:
    PartParser();
    PartParser(const PartParser &) = delete;
    PartParser &operator=(const PartParser &) = delete;
    ~PartParser();

    void Bind(const string &partContent);

    string Content();
    string FileName();
    int ContentSize();

    string ContentType();
    PartType GetPartType();

private:
    void mapHeader();
    void mapSerialize(const string &src);

private:
    PartType m_eType;
    string m_sContent;
    std::vector<string> m_vctContent;
    map<string, string> m_mapHeader;
};

class MultiPartParser {
public:
    MultiPartParser(const string &boundary);
    MultiPartParser(const MultiPartParser &) = delete;
    MultiPartParser &operator=(const MultiPartParser &) = delete;
    ~MultiPartParser();

    void Bind(const string &totalBody);
    PartParser *GetPart(int index);
    int PartCount();

private:
    int m_nMultiPartCount; //文件个数
    string m_sBoundary; //分割字符串
    std::vector<PartParser *> m_vctPartParser;
    std::vector<string> m_vctPartContent;
    std::vector<int> m_vctPartLength;
};

#endif //XBAT_MULTIPART_PARSER_H
