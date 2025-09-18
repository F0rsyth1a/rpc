#ifndef NET_TINYPB_TINYPB_CODEC_H
#define NET_TINYPB_TINYPB_CODEC_H

#include<stdint.h>

#include"../abstract_codec.h"
#include"../abstract_data.h"
#include"tinypb_data.h"

namespace tinyrpc
{

class TinyPbCodeC : public AbstractCodeC
{
public:
    TinyPbCodeC(){};
    ~TinyPbCodeC(){};
    void encode(TcpBuffer *buf, AbstractData *data);
    void decode(TcpBuffer *buf, AbstractData *data);
    virtual ProtocalType get_protocal_type();
    const char *encode_Pbdata(TinyPbStruct *data, int &len);
};

}

#endif