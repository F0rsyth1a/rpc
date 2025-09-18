#include<vector>
#include<algorithm>
#include<sstream>
#include<memory>
#include<string.h>

#include"tinypb_codec.h"
#include"tinypb_data.h"
#include"../byte.h"
#include"../abstract_data.h"
#include"../../comm/log.h"
#include"../../comm/msg_req.h"

namespace tinyrpc
{

static const char PB_START = 0x02;
static const char PB_END = 0x03;
static const int MSG_REQ_LEN = 20;

void TinyPbCodeC::encode(TcpBuffer *buf, AbstractData *data)
{
    if(!buf || !data){
        ERROR_LOG << "encode error, buf/data is nullptr";
        return ;
    }
    TinyPbStruct *tmp = dynamic_cast<TinyPbStruct *>(data);

    int len = 0;
    const char *t = encode_Pbdata(tmp, len);
    if(t == nullptr || len == 0 || !tmp -> encode_succ_){
        ERROR_LOG << "encode error";
        data -> encode_succ_ = false;
        return ;
    }
    DEBUG_LOG << "encode package len = " << len;
    if(buf != nullptr){
        buf -> write_buf(t, len);
        DEBUG_LOG << "succeed encode and write to buf, write_idx = " << buf -> write_idx();
    }
    data = tmp;
    if(t){
        free((void *)t);
        t = NULL;
    }
}

const char* TinyPbCodeC::encode_Pbdata(TinyPbStruct *data, int &len)
{
    if(data -> service_full_name_.empty()){
        ERROR_LOG << "parse error, service name is empty";
        data -> encode_succ_ = false;
        return nullptr;
    }
    if(data -> msg_req_.empty()){
        data -> msg_req_ = MsgReqUtil::gen_msg_num();
        data -> msg_req_len_ = data -> msg_req_.length();
        DEBUG_LOG << "gen msgno = " << data -> msg_req_;
    }

    int32_t pb_len = 
        // PB_START + PB_END
        // msg_req_len, service_name_len, err_code, err_info_len, checksum
        2 * sizeof(char) + 6 * sizeof(int32_t) 
        + data -> pb_data_.length() 
        + data -> service_full_name_.length() 
        + data -> err_info_.length();
    
    DEBUG_LOG << "encode pb_len = " << pb_len;
    char *buf = reinterpret_cast<char *>(malloc(pb_len));
    char *tmp = buf;
    *tmp = PB_START;
    tmp ++;

    // 写入 msg_req_len + 内容
    int32_t msg_req_len = data -> msg_req_.length();
    DEBUG_LOG << "msg_req_len = " << msg_req_len;
    int32_t msg_req_len_net = htonl(msg_req_len);
    memcpy(tmp, &msg_req_len_net, sizeof(int32_t));
    tmp += sizeof(int32_t);
    if(msg_req_len != 0){
        memcpy(tmp, &(data -> msg_req_[0]), msg_req_len);
        tmp += msg_req_len;
    }

    // 写入 service_name_len + 内容
    int32_t service_full_name_len = data -> service_full_name_.length();
    DEBUG_LOG << "src service_full_name_len = " << service_full_name_len;
    int32_t service_full_name_len_net = htonl(service_full_name_len);
    memcpy(tmp, &service_full_name_len_net, sizeof(int32_t));
    tmp += sizeof(int32_t);
    if(service_full_name_len != 0){
        memcpy(tmp, &(data -> service_full_name_[0]), service_full_name_len);
        tmp += service_full_name_len;
    }

    // 写入 err_code
    int32_t err_code = data -> err_code_;
    DEBUG_LOG << "err_code = " << err_code;
    int32_t err_code_net = htonl(err_code);
    memcpy(tmp, &err_code_net, sizeof(int32_t));
    tmp += sizeof(int32_t);

    // 写入 err_info_len + 内容
    int32_t err_info_len = data -> err_info_.length();
    DEBUG_LOG << "err_info_len = " << err_info_len;
    int32_t err_info_len_net = htonl(err_info_len);
    memcpy(tmp, &err_info_len_net, sizeof(int32_t));
    tmp += sizeof(int32_t);
    if(err_info_len != 0){
        memcpy(tmp, &(data -> err_info_[0]), err_info_len);
        tmp += err_info_len;
    }

    // 写入 pb_data
    memcpy(tmp, &(data -> pb_data_[0]), data -> pb_data_.length());
    tmp += data -> pb_data_.length();
    DEBUG_LOG << "pb_data_len = " << data -> pb_data_.length();

    // 写入 checksum
    int32_t checksum = 1;
    int32_t checksum_net = htonl(checksum);
    memcpy(tmp, &checksum_net, sizeof(int32_t));
    tmp += sizeof(int32_t);

    *tmp = PB_END;

    data -> pb_len_ = pb_len;
    data -> msg_req_len_ = msg_req_len;
    data -> servic_name_len_ = service_full_name_len;
    data -> err_info_len_ = err_info_len;

    data -> check_num_ = checksum;
    data -> encode_succ_ = true;

    len = pb_len;

    return buf;
}

void TinyPbCodeC::decode(TcpBuffer *buf, AbstractData *data)
{
    if(!buf || !data){
        ERROR_LOG << "decode error, buf or data is nullptr";
        return ;
    }

    std::vector<char> tmp = buf -> get_buf_vec();
    int start_idx = buf -> read_idx();
    int end_idx = -1;
    int32_t pb_len = -1;

    bool parse_full_pack = false;

    for(int i = start_idx; i < buf -> write_idx(); i ++){
        if(tmp[i] != PB_START || i + 1 >= buf -> write_idx()) continue;
        
        pb_len = get_int32_from_netbyte(&tmp[i + 1]);
        DEBUG_LOG << "parse pb_len = " << pb_len;
        int j = i + pb_len - 1;
        DEBUG_LOG << "j = " << j << ", i = " << i;

        if(j >= buf -> write_idx()){
            continue;
        }
        if(tmp[j] == PB_END){
            start_idx = i;
            end_idx = j;
            parse_full_pack = true;
            break;
        }
    }

    if(!parse_full_pack){
        DEBUG_LOG << "not parse full package";
        return ;
    }

    buf -> recycle_read(end_idx + 1 - start_idx);

    DEBUG_LOG << "read_buf sz = " << buf -> get_buf_vec().size() << "\nread_idx = " << buf -> read_idx() << "\nwrite_idx = " << buf -> write_idx();

    TinyPbStruct *pb_st = dynamic_cast<TinyPbStruct *>(data);
    pb_st -> pb_len_ = pb_len;
    pb_st -> decode_succ_ = false;

    int msg_req_len_idx = start_idx + sizeof(char) + sizeof(int32_t);
    if(msg_req_len_idx >= end_idx){
        ERROR_LOG << "parse error, msg_req_len_idx[" << msg_req_len_idx << "] >= end_idx[" << end_idx << "]";
        return ;
    }

    pb_st -> msg_req_len_ = get_int32_from_netbyte(&tmp[msg_req_len_idx]);
    if(pb_st -> msg_req_len_ == 0){
        ERROR_LOG << "parse error, msg_req empty";
        return ;
    }

    DEBUG_LOG << "msg_req_len = " << pb_st -> msg_req_len_;
    int msg_req_idx = msg_req_len_idx + sizeof(int32_t);
    DEBUG_LOG << "msg_req_len_idx = " << msg_req_idx;

    char msg_req[50] = {0};
    
    memcpy(&msg_req[0], &tmp[msg_req_idx], pb_st -> msg_req_len_);
    pb_st -> msg_req_ = std::string(msg_req);
    DEBUG_LOG << "msg_req = " << pb_st -> msg_req_;

    int service_name_len_idx = msg_req_idx + pb_st -> msg_req_len_;
    if(service_name_len_idx >= end_idx){
        ERROR_LOG << "parse error, service_name_len_idx[" << service_name_len_idx << "] >= end_idx[" << end_idx << "]";
        return ;
    }

    DEBUG_LOG << "service_name_len_idx = " << service_name_len_idx;
    int service_name_idx = service_name_len_idx + sizeof(int32_t);

    if(service_name_idx >= end_idx){
        ERROR_LOG << "parse error, service_name_idx[" << service_name_idx << "] >= end_idx[" << end_idx << "]";
        return ;
    }

    pb_st -> servic_name_len_ = get_int32_from_netbyte(&tmp[service_name_len_idx]);

    if(pb_st -> servic_name_len_ > pb_len){
        ERROR_LOG << "parse error, service_name_len[" << pb_st -> servic_name_len_ << "] >= pb_len[" << pb_len << "]";
        return;
    }
    DEBUG_LOG << "service_name_len = " << pb_st -> servic_name_len_;

    char service_name[512] = {0};

    memcpy(&service_name[0], &tmp[service_name_idx], pb_st -> servic_name_len_);
    pb_st -> service_full_name_ = std::string(service_name);
    DEBUG_LOG << "service_name = " << pb_st -> service_full_name_;

    int err_code_idx = service_name_idx + pb_st -> servic_name_len_;
    pb_st -> err_code_ = get_int32_from_netbyte(&tmp[err_code_idx]);

    int err_info_len_idx = err_code_idx + sizeof(int32_t);

    if(err_info_len_idx >= end_idx){
        ERROR_LOG << "parse error, err_info_len_idx[" << err_info_len_idx << "] >= end_idx[" << end_idx << "]";
        return ;
    }
    
    pb_st -> err_info_len_ = get_int32_from_netbyte(&tmp[err_info_len_idx]);
    DEBUG_LOG << "err_info_len = " << pb_st -> err_info_len_;
    int err_info_idx = err_info_len_idx + sizeof(int32_t);

    char err_info[512] = {0};

    memcpy(&err_info[0], &tmp[err_info_idx], pb_st -> err_info_len_);
    std::string(err_info);

    int pb_data_len = 
        pb_st -> pb_len_ - 
        pb_st -> servic_name_len_ -
        pb_st -> msg_req_len_ -
        pb_st -> err_info_len_ -
        2 * sizeof(char) - 6 * sizeof(int32_t);
    
    int pb_data_idx = err_info_idx + pb_st -> err_info_len_;
    DEBUG_LOG << "pb_data_idx = " << pb_data_idx << ", pb_data_len = " << pb_data_len;

    if(pb_data_idx >= end_idx){
        ERROR_LOG << "parse error, pb_data_idx[" << pb_data_idx << "] >= end_idx[" << end_idx << "]";
        return ;
    }

    std::string pb_data_str(&tmp[pb_data_idx], pb_data_len);
    pb_st -> pb_data_ = pb_data_str;

    pb_st -> decode_succ_ = true;
    data = pb_st;
}

ProtocalType TinyPbCodeC::get_protocal_type()
{
    return TinyPb;
}

}