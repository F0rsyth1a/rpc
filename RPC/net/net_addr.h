#ifndef NET_NET_ADDR_H
#define NET_NET_ADDR_H

#include<sys/types.h>
#include<sys/socket.h>
#include<sys/un.h>
#include<arpa/inet.h>
#include<netinet/in.h>
#include<unistd.h>
#include<string>
#include<memory>

namespace tinyrpc
{

class NetAddress
{
public:
    typedef std::shared_ptr<NetAddress> ptr;
    virtual sockaddr *get_sock_addr() = 0;
    virtual int get_family() const = 0;
    virtual std::string to_str() const = 0;
    virtual socklen_t get_sock_len() const = 0;
};

class IPAddress : public NetAddress
{
public:
    IPAddress(const std::string &ip, uint16_t port);
    IPAddress(const std::string &addr);
    IPAddress(uint16_t port);
    IPAddress(sockaddr_in addr);

    sockaddr *get_sock_addr();
    int get_family() const;
    socklen_t get_sock_len() const;
    std::string to_str() const;
    std::string get_ip() const {return ip_;}
    int get_port() const {return port_;}

    static bool check_IPAddr(const std::string &addr);

private:
    std::string ip_;
    uint16_t port_;
    sockaddr_in addr_;
};

class UnixDomainAddress : public NetAddress
{
public:
    UnixDomainAddress(std::string &path);
    UnixDomainAddress(sockaddr_un addr);

    sockaddr *get_sock_addr();
    int get_family() const;
    socklen_t get_sock_len() const;
    std::string get_path() const {return path_;}
    std::string to_str() const;

private:
    std::string path_;
    sockaddr_un addr_;
};

}

#endif