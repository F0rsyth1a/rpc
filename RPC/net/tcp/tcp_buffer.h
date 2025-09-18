#ifndef TCP_TCP_BUFFER_H
#define TCP_TCP_BUFFER_H

#include<vector>
#include<memory>

namespace tinyrpc
{

class TcpBuffer
{
public:
    typedef std::shared_ptr<TcpBuffer> ptr;
    explicit TcpBuffer(int sz);
    ~TcpBuffer();
    int read_able();
    int write_able();
    int read_idx() const;
    int write_idx() const;
    void write_buf(const char *buf, int sz);
    void read_buf(std::vector<char> &re, int sz);
    void read_from_buf(std::vector<char> &re, int sz);
    void resize_buf(int sz);
    void clear_buf();
    int get_sz();
    std::vector<char> get_buf_vec();
    std::string get_buf_str();
    void recycle_read(int idx);
    void recycle_write(int idx);
    void adjust_buf();

    std::vector<char> buf_;

private:
    int read_idx_ {0};
    int write_idx_ {0};
    int sz_ {0};
};

}

#endif