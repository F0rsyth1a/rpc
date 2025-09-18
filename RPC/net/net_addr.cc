#include<sys/types.h>
#include<sys/socket.h>
#include<sys/un.h>
#include<arpa/inet.h>
#include<netinet/in.h>
#include<unistd.h>
#include<string>
#include<sstream>

#include"net_addr.h"
#include"../comm/log.h"

namespace tinyrpc
{

bool IPAddress::check_IPAddr(const std::string &addr)
{
    size_t i = addr.find(':');
    if(i == std::string::npos || !i || i == addr.size() - 1) return false;

    std::string ip = addr.substr(0, i);
    std::string port = addr.substr(i + 1);
    int t = 0;
    try{
        t = std::stoi(port);
    }
    catch(...){
        return false;
    }

    if(t < 0 || t >= 65536) return false;
    struct in_addr tt;
    return inet_pton(AF_INET, ip.c_str(), &tt) == 1;
}

IPAddress::IPAddress(const std::string &ip, uint16_t port) :
    ip_(ip), port_(port)
{
    memset(&addr_, 0, sizeof addr_);
    addr_.sin_family = AF_INET;
    if(inet_pton(AF_INET, ip_.c_str(), &addr_.sin_addr) != 1){
        ERROR_LOG << "invalid IP address: " << ip_;
    }
    addr_.sin_port = htons(port_);

    DEBUG_LOG << "create ipv4 address succeed: " << to_str();
}

IPAddress::IPAddress(sockaddr_in addr) : 
    addr_(addr)
{
    char tmp[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr_.sin_addr, tmp, sizeof tmp);
    ip_ = std::string(tmp);
    port_ = ntohs(addr_.sin_port);

    DEBUG_LOG << "ip: " << ip_ << "; port: " << port_;
}

IPAddress::IPAddress(const std::string &addr)
{
    size_t i = addr.find(':');
    if(!i || i == std::string::npos || i == addr.size() - 1){
        ERROR_LOG << "invalid addr: " << addr;
        return ;
    }

    ip_ = addr.substr(0, i);
    std::string port = addr.substr(i + 1);
    try{
        port_ = std::stoi(port);
    }
    catch(...){
        ERROR_LOG << "invalid port in addr: " << addr;
    }
    if(port_ < 0 || port_ >= 65536){
        ERROR_LOG << "invalid port in addr: " << addr;
    }

    memset(&addr_, 0, sizeof addr_);
    addr_.sin_family = AF_INET;
    if(inet_pton(AF_INET, ip_.c_str(), &addr_.sin_addr) != 1){
        ERROR_LOG << "invalid IP address: " << ip_;
    }
    addr_.sin_port = htons(port_);

    DEBUG_LOG << "create ipv4 address succeed: " << to_str();
}

IPAddress::IPAddress(uint16_t port) :
    port_(port)
{
    memset(&addr_, 0, sizeof addr_);
    addr_.sin_family = AF_INET;
    addr_.sin_addr.s_addr = INADDR_ANY;
    addr_.sin_port = htons(port_);

    DEBUG_LOG << "create ipv4 address succeed: " << to_str();
}

int IPAddress::get_family() const
{
    return addr_.sin_family;
}

sockaddr* IPAddress::get_sock_addr()
{
    return reinterpret_cast<sockaddr *>(&addr_);
}

std::string IPAddress::to_str() const
{
    std::stringstream ss;
    ss << ip_ << ":" << port_;
    return ss.str();
}

socklen_t IPAddress::get_sock_len() const
{
    return sizeof(addr_);
}

UnixDomainAddress::UnixDomainAddress(std::string &path) : 
    path_(path)
{
    memset(&addr_, 0, sizeof addr_);
    unlink(path_.c_str());
    addr_.sun_family = AF_INET;
    strcpy(addr_.sun_path, path_.c_str());
}

UnixDomainAddress::UnixDomainAddress(sockaddr_un addr) :
    addr_(addr)
{
    path_ = addr_.sun_path;
}

int UnixDomainAddress::get_family() const
{
    return addr_.sun_family;
}

sockaddr* UnixDomainAddress::get_sock_addr()
{
    return reinterpret_cast<sockaddr *>(&addr_);
}

socklen_t UnixDomainAddress::get_sock_len() const
{
    return sizeof(addr_);
}

std::string UnixDomainAddress::to_str() const
{
    return path_;
}

}