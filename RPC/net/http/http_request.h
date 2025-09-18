#ifndef NET_HTTP_HTTP_REQUEST_H
#define NET_HTTP_HTTP_REQUEST_H

#include<string>
#include<memory>
#include<map>

#include"../abstract_data.h"
#include"http_define.h"

namespace tinyrpc
{

class HTTPRequest : public AbstractData
{
public:
    typedef std::shared_ptr<HTTPRequest> ptr;

    HTTPMethod req_method_;
    std::string req_path_;
    std::string req_query_;
    std::string req_version_;
    HTTPRequestHeader req_header_;
    std::string req_body_;

    std::map<std::string, std::string> query_maps_;
};

}

#endif