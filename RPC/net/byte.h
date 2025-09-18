#ifndef NET_BYTE_H
#define NET_BYTE_H

#include<stdint.h>
#include<string.h>
#include<arpa/inet.h>

namespace tinyrpc
{

int32_t get_int32_from_netbyte(const char *buf)
{
    int32_t tmp;
    memcpy(&tmp, buf, sizeof tmp);
    return ntohl(tmp);
}

}

#endif