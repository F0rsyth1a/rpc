#ifndef NET_ABSTRACT_DATA_H
#define NET_ABSTRACT_DATA_H

namespace tinyrpc
{

class AbstractData
{
public:
    AbstractData() = default;
    virtual ~AbstractData(){};

    bool decode_succ_ {false};
    bool encode_succ_ {false};
};

}

#endif