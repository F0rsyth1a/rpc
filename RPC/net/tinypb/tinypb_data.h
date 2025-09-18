#ifndef NET_TINYPB_TINYPB_DATA_H
#define NET_TINYPB_TINYPB_DATA_H

#include<stdint.h>
#include<vector>
#include<string>

#include"../abstract_data.h"
#include"../../comm/log.h"

namespace tinyrpc
{

class TinyPbStruct : public AbstractData
{
public:
    typedef std::shared_ptr<TinyPbStruct> pb_ptr;

    TinyPbStruct() = default;
    ~TinyPbStruct() = default;
    TinyPbStruct(const TinyPbStruct &) = default;
    TinyPbStruct& operator =(const TinyPbStruct &) = default;
    TinyPbStruct(TinyPbStruct &&) = default;
    TinyPbStruct& operator =(TinyPbStruct &&) = default;

    // min of package is: 1 + 4 + 4 + 4 + 4 + 4 + 4 + 1 = 26 bytes

    int32_t pb_len_ {0};

    int32_t msg_req_len_ {0};
    std::string msg_req_;

    int32_t servic_name_len_ {0};
    std::string service_full_name_;

    int32_t err_code_ {0};
    int32_t err_info_len_ {0};
    std::string err_info_;

    std::string pb_data_;
    
    int32_t check_num_ {-1};
};

}

#endif

