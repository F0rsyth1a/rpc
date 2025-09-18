#ifndef NET_ABSTRACT_CODEC_H
#define NET_ABSTRACT_CODEC_H

#include<string>
#include<memory>

#include"tcp/tcp_buffer.h"
#include"abstract_data.h"

namespace tinyrpc
{

enum ProtocalType
{
    TinyPb = 1,
    HTTP = 2,
};

class AbstractCodeC
{
public:
    typedef std::shared_ptr<AbstractCodeC> ptr;

    AbstractCodeC(){}
    virtual ~AbstractCodeC(){}
    virtual void encode(TcpBuffer *buf, AbstractData *data) = 0;
    virtual void decode(TcpBuffer *buf, AbstractData *data) = 0;
    virtual ProtocalType get_protocal_type() = 0;
};

}

#endif