#include<string>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include<unistd.h>
#include<random>

#include"log.h"
#include"config.h"
#include"msg_req.h"

namespace tinyrpc
{

extern Config::ptr gRpcConfig;

static thread_local std::string msg_req_num_tl;
static thread_local std::string max_msg_req_num_tl;

static int g_rand_fd = -1;

std::string MsgReqUtil::gen_msg_num()
{
    int msg_req_len = 20;
    if(gRpcConfig){
        msg_req_len = gRpcConfig -> msg_req_len_;
    }

    if(msg_req_num_tl.empty() || msg_req_num_tl == max_msg_req_num_tl){
        if(g_rand_fd == -1){
            g_rand_fd = open("/dev/urandom", O_RDONLY);
        }
        std::string res(msg_req_len, 0);
        if(read(g_rand_fd, &res[0], msg_req_len) != msg_req_len){
            ERROR_LOG << "read /dev/urandom data less " << msg_req_len << "bytes";
            return "";
        }
        max_msg_req_num_tl = "";
        for(int i = 0; i < msg_req_len; i ++){
            uint8_t x = (uint8_t)res[i] % 10;
            res[i] = x + '0';
            max_msg_req_num_tl += "9";
        }
        msg_req_num_tl = res;
    }
    else{
        int i = msg_req_num_tl.length() - 1;
        while(msg_req_num_tl[i] == '9' && i >= 0) i --;
        if(i >= 0){
            msg_req_num_tl[i] += 1;
            for(size_t j = i + 1; j < msg_req_num_tl.length(); j ++){
                msg_req_num_tl[j] = '0';
            }
        }
    }

    DEBUG_LOG << "gen msg_req_num: " << msg_req_num_tl;
    return msg_req_num_tl;
}

}