#ifndef COMM_MSG_REQ_H
#define COMM_MSG_REQ_H

#include<string>

namespace tinyrpc
{

class MsgReqUtil
{
public:
    static std::string gen_msg_num();
};

}

#endif