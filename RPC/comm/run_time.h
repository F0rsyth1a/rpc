#ifndef COMM_RUN_TIME_H
#define COMM_RUN_TIME_H

#include<string>

namespace tinyrpc
{
    class RunTime{
    public:
        //请求编号
        std::string msg_no_;
        //接口名
        std::string interface_name_;
    };
}

#endif