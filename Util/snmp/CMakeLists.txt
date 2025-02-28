set(TARGET_NAME "snmp")

add_library(${TARGET_NAME})

target_include_directories(${TARGET_NAME} PUBLIC "./")
target_sources(${TARGET_NAME} PRIVATE
        "asn1.cc"
        "message.cc"
        "pdu.cc"
        "snmp.cc"
        "tlv_pool.cc"
        "usm.cc"
)


