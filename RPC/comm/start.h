#ifndef COMM_START_H
#define COMM_START_H

#include<google/protobuf/service.h>
#include<memory>
#include<stdio.h>
#include<functional>

#include"log.h"


namespace tinyrpc
{

void init_conf(const char *file);

void start_rpc_server();

Config::ptr get_conf();

}

#endif