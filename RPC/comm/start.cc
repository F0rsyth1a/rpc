#include<google/protobuf/service.h>

#include"start.h"
#include"log.h"
#include"config.h"
#include"../coroutine/coroutine_hook.h"

namespace tinyrpc
{

tinyrpc::Config::ptr gRpcConfig;
tinyrpc::Logger::ptr gRpcLogger;

}