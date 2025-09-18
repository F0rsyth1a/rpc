#ifndef NET_TCP_ABSTRACT_SLOT_H
#define NET_TCP_ABSTRACT_SLOT_H

#include<memory>
#include<functional>

namespace tinyrpc
{

template<class T>
class AbstractSlot
{
public:
    typedef std::shared_ptr<AbstractSlot> ptr;
    typedef std::weak_ptr<T> weakPtr;
    typedef std::shared_ptr<T> sharedPtr;

    AbstractSlot(weakPtr ptr, std::function<void(sharedPtr)> cb) :
        weak_ptr_(ptr),
        cb_(cb)
    {

    }

    ~AbstractSlot()
    {
        sharedPtr ptr = weak_ptr_.lock();
        if(ptr){
            cb_(ptr);
        }
    }

private:
    weakPtr weak_ptr_;
    std::function<void(sharedPtr)> cb_;
    
};

}

#endif