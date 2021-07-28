//
// Created by zhangyongchang on 2019/11/14.
//

#ifndef SNMP_TYPES_H
#define SNMP_TYPES_H

#include <string>
#include <vector>
#include <map>

using namespace std;

#define SNMP_PDU_HEADER_MAXSIZE                         30

#define SNMP_VERSION_1                                  0
#define SNMP_VERSION_2C                                 1
#define SNMP_VERSION_3                                  3

//COUNTER (32 bit unsigned), TIME_TICKS (32 bit unsigned, in 1/10s)
#define TAG_COUNTER                                     0x41
#define TAG_GAUGE                                       0x42
#define TAG_TIME_TICKS                                  0x43
#define TAG_NO_SUCH_OBJECT                              0x80
#define TAG_NO_SUCH_INSTANCE                            0x81
#define TAG_END_OF_MIB_VIEW                             0x82
#define TAG_SNMP_GET                                    0xA0
#define TAG_SNMP_GETNEXT                                0xA1
#define TAG_SNMP_RESPONSE                               0xA2
#define TAG_SNMP_SET                                    0xA3
#define TAG_SNMP_GETBULK                                0xA5
#define TAG_SNMP_INFORM                                 0xA6
#define TAG_SNMP_TRAP                                   0xA7
#define TAG_SNMP_REPORT                                 0xA8

#define SNMP_STATUS_OK                                  0
#define SNMP_STATUS_TOO_BIG                             1
#define SNMP_STATUS_NO_SUCH_NAME                        2
#define SNMP_STATUS_BAD_VALUE                           3
#define SNMP_STATUS_READ_ONLY                           4
#define SNMP_STATUS_GEN_ERR                             5
#define SNMP_STATUS_NO_ACCESS                           6
#define SNMP_STATUS_WRONG_TYPE                          7
#define SNMP_STATUS_WRONG_LENGTH                        8
#define SNMP_STATUS_WRONG_ENCODING                      9
#define SNMP_STATUS_WRONG_VALUE                         10
#define SNMP_STATUS_NO_CREATION                         11
#define SNMP_STATUS_INCONSISTENT_VALUE                  12
#define SNMP_STATUS_RESOURCE_UNAVAILABLE                13
#define SNMP_STATUS_COMMIT_FAILED                       14
#define SNMP_STATUS_UNDO_FAILED                         15
#define SNMP_STATUS_AUTHORIZATION_ERROR                 16
#define SNMP_STATUS_NOT_WRITABLE                        17
#define SNMP_STATUS_INCONSISTENT_NAME                   18

#define USM_TIME_WINDOW			            150
#define USM_MD5_AND_SHA_AUTH_LEN        12      /* bytes */
#define USM_HMAC128SHA224_AUTH_LEN      16      /* OPTIONAL */
#define USM_HMAC192SHA256_AUTH_LEN      24      /* MUST */
#define USM_HMAC256SHA384_AUTH_LEN      32      /* OPTIONAL */
#define USM_HMAC384SHA512_AUTH_LEN      48      /* SHOULD */
#define USM_MAX_AUTHSIZE                USM_HMAC384SHA512_AUTH_LEN

/*
 * security values
 */
#define SNMP_SEC_MODEL_ANY		        0
#define SNMP_SEC_MODEL_SNMPv1		      1
#define SNMP_SEC_MODEL_SNMPv2c		    2
#define SNMP_SEC_MODEL_USM		        3
#define SNMP_SEC_MODEL_TSM            4
#define SNMP_SEC_MODEL_SNMPv2p		    256


#define ERROR_OK                                        0
#define ERROR_UNKNOW                                    -1
#define ERROR_BER_PARSE                                 -2
#define ERROR_MSG_PARSE                                 -3
#define ERROR_PDU_PARSE                                 -4
#define ERROR_VERSION                                   -5
#define ERROR_PDU_TYPE                                  -6
#define ERROR_BLD_OID                                   -7
#define ERROR_BLD_PDU                                   -8
#define ERROR_REPORT_ENGINE_ID                          -9
#define ERROR_REPORT_USER_NAME                          -10
#define ERROR_REPORT_TIME_WINDOW                        -11
#define ERROR_REPORT_INVALID_MSG                        -12

/*
 	// RFC 3412 Section 5
	snmpUnknownSecurityModels reportStatusOid = "1.3.6.1.6.3.11.2.1.1.0"
	snmpInvalidMsgs           reportStatusOid = "1.3.6.1.6.3.11.2.1.2.0"
	snmpUnknownPDUHandlers    reportStatusOid = "1.3.6.1.6.3.11.2.1.3.0"
	// RFC 3413 Section 4.1.2
	snmpUnavailableContexts reportStatusOid = "1.3.6.1.6.3.12.1.4.0"
	snmpUnknownContexts     reportStatusOid = "1.3.6.1.6.3.12.1.5.0"
	// RFC 3414 Section 5
	usmStatsUnsupportedSecLevels reportStatusOid = "1.3.6.1.6.3.15.1.1.1.0"
	usmStatsNotInTimeWindows     reportStatusOid = "1.3.6.1.6.3.15.1.1.2.0"
	usmStatsUnknownUserNames     reportStatusOid = "1.3.6.1.6.3.15.1.1.3.0"
	usmStatsUnknownEngineIDs     reportStatusOid = "1.3.6.1.6.3.15.1.1.4.0"
	usmStatsWrongDigests         reportStatusOid = "1.3.6.1.6.3.15.1.1.5.0"
	usmStatsDecryptionErrors     reportStatusOid = "1.3.6.1.6.3.15.1.1.6.0"
 *
 */

#define SNMP_INVALID_MSGS                2
#define USM_STATS_NOTINTIMEWINDOWS       7
#define USM_STATS_UNKNOWN_USERNAMES      8
#define USM_STATUS_UNKNOWN_ENGINEIDS     9

const char kHexTable[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};

const map<int, vector<unsigned char>> kReportStatusOid {
    {SNMP_INVALID_MSGS, {43,6,1,6,3,11,2,1,1,0}},
    {USM_STATS_NOTINTIMEWINDOWS, {43,6,1,6,3,15,1,1,2,0}},
    {USM_STATS_UNKNOWN_USERNAMES, {43,6,1,6,3,15,1,1,3,0}},
    {USM_STATUS_UNKNOWN_ENGINEIDS, {43,6,1,6,3,15,1,1,4,0}}
};

// An argument for creating a SNMP Object
struct SNMPArguments {
    int Version; // SNMP version to use
    string Network; // The default is `udp`
    string Address;//
    int Port;
    int Timeout;// Request timeout (The default is 5sec)
    int Retries;// Number of retries (The default is `0`)
    int MessageMaxSize;// Maximum size of an SNMP message (The default is `1400`)
    string Community; // Community (V1 or V2c specific)
    string UserName;// Security name (V3 specific)
    int SecurityLevel; // Security level (V3 specific)
    string AuthPassword;// Authentication protocol pass phrase (V3 specific)
    string AuthProtocol;// Authentication protocol (V3 specific)  MD5/SHA
    string PrivPassword;// Privacy protocol pass phrase (V3 specific)
    string PrivProtocol;// Privacy protocol (V3 specific) DES/AES
    string SecurityEngineId;// Security engine ID (V3 specific)
    string ContextEngineId;// Context engine ID (V3 specific)
    string ContextName;// Context name (V3 specific)
    int authEngineBoots;
    int authEngineTime;
    int64_t LastTime;

    SNMPArguments():
    Version(SNMP_VERSION_2C),
    Port(161),
    Timeout(5),
    Retries(3),
    MessageMaxSize(65536),
    SecurityLevel(0),
    authEngineBoots(0),
    authEngineTime(0),
    LastTime(0){

    }
};


#endif //SNMP_TYPES_H
