#include<unistd.h>
#include<string.h>

#include"tcp_buffer.h"
#include"../../comm/log.h"

namespace tinyrpc
{

TcpBuffer::TcpBuffer(int sz)
{
    buf_.resize(sz);
}

TcpBuffer::~TcpBuffer(){}

int TcpBuffer::read_able()
{
    return write_idx_ - read_idx_;
}

int TcpBuffer::write_able()
{
    return buf_.size() - write_idx_;
}

int TcpBuffer::read_idx() const
{
    return read_idx_;
}

int TcpBuffer::write_idx() const
{
    return write_idx_;
}

void TcpBuffer::resize_buf(int sz)
{
    std::vector<char> tmp(sz);
    int t = std::min(sz, read_able());
    memcpy(&tmp[0], &buf_[read_idx_], t);
    buf_.swap(tmp);
    read_idx_ = 0;
    write_idx_ = read_idx_ + t;
}

void TcpBuffer::write_buf(const char *buf, int sz)
{
    if(sz > write_able()){
        int new_sz = (int)(1.5 * (write_idx_ + sz));
        resize_buf(new_sz);
    }
    memcpy(&buf_[write_idx_], buf, sz);
    write_idx_ += sz;
}

void TcpBuffer::read_buf(std::vector<char>& re, int sz)
{
    if(read_able() == 0){
        DEBUG_LOG << "read buf is empty";
        return ;
    }

    int t = std::min(sz, read_able());
    re.resize(t);
    memcpy(&re[0], &buf_[read_idx_], t);
    read_idx_ += t;
    adjust_buf();
}

void TcpBuffer::adjust_buf()
{
    if(read_idx_ <= static_cast<int>(buf_.size() / 3)) return ;

    std::vector<char> new_buf(buf_.size());
    int cnt = read_able();
    memcpy(&new_buf[0], &buf_[read_idx_], cnt);
    buf_.swap(new_buf);
    write_idx_ = cnt;
    read_idx_ = 0;
    new_buf.clear();
}

int TcpBuffer::get_sz()
{
    return buf_.size();
}

void TcpBuffer::clear_buf()
{
    buf_.clear();
    read_idx_ = write_idx_ = 0;
}

void TcpBuffer::recycle_read(int idx)
{
    int t = read_idx_ + idx;
    if(t > (int)buf_.size()){
        ERROR_LOG << "recycle_read error";
        return ;
    }
    read_idx_ = t;
    adjust_buf();
}
void TcpBuffer::recycle_write(int idx)
{
    int t = write_idx_ + idx;
    if(t > (int)buf_.size()){
        ERROR_LOG << "recycle_write error";
        return ;
    }
    write_idx_ = t;
    adjust_buf();
}

std::string TcpBuffer::get_buf_str()
{
    std::string t(read_able(), '0');
    memcpy(&t[0], &buf_[read_idx_], read_able());
    return t;
}

std::vector<char> TcpBuffer::get_buf_vec()
{
    return buf_;
}

}