#include "http_server.h"

#include "logger.h"

#include <json/json.h>

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace gateway {

namespace {

// 解析 HTTP body JSON → 扁平 params map（值为字符串化）
std::map<std::string, std::string> parse_params(const std::string& body) {
    std::map<std::string, std::string> params;
    Json::Value root;
    Json::Reader reader;
    if (!body.empty() && reader.parse(body, root) && root.isObject()) {
        for (const auto& key : root.getMemberNames()) {
            const Json::Value& v = root[key];
            if (v.isString()) {
                params[key] = v.asString();
            } else if (v.isInt()) {
                params[key] = std::to_string(v.asInt());
            } else {
                params[key] = v.asString();
            }
        }
    }
    return params;
}

http::response<http::string_body> json_response(const std::string& body, unsigned version) {
    http::response<http::string_body> resp;
    resp.version(version);
    resp.result(http::status::ok);
    resp.set(http::field::server, "smart-campus-gate");
    resp.set(http::field::content_type, "application/json");
    resp.body() = body;
    resp.prepare_payload();
    return resp;
}

}  // namespace

HttpSession::HttpSession(tcp::socket socket, MainClient& main)
    : socket_(std::move(socket)), main_(main) {}

void HttpSession::run() { read_request(); }

void HttpSession::read_request() {
    auto self = shared_from_this();
    http::async_read(socket_, buffer_, req_, [self](beast::error_code ec, std::size_t /*n*/) {
        if (ec == http::error::end_of_stream) {
            self->close();
            return;
        }
        if (ec) {
            return;
        }
        self->handle_request();
    });
}

void HttpSession::handle_request() {
    auto resp = std::make_shared<http::response<http::string_body>>(dispatch(req_, main_));
    auto self = shared_from_this();
    http::async_write(socket_, *resp, [self, resp](beast::error_code ec, std::size_t /*n*/) {
        if (!ec) {
            self->close();
        }
    });
}

void HttpSession::close() {
    beast::error_code ec;
    socket_.shutdown(tcp::socket::shutdown_send, ec);
}

http::response<http::string_body> HttpSession::dispatch(const http::request<http::string_body>& req,
                                                        MainClient& main) {
    if (req.method() != http::verb::post) {
        return json_response("{\"code\":6,\"msg\":\"未知接口\"}", req.version());
    }

    std::map<std::string, std::string> params = parse_params(req.body());
    int code = 0;
    std::string body;
    main.handle_http(std::string(req.target()), params, &code, &body);
    return json_response(body, req.version());
}

HttpServer::HttpServer(net::io_context& io, const tcp::endpoint& ep, MainClient& main)
    : io_(io), acceptor_(io, ep), main_(main) {
    acceptor_.set_option(net::socket_base::reuse_address(true));
    do_accept();
}

void HttpServer::do_accept() {
    acceptor_.async_accept([this](beast::error_code ec, tcp::socket socket) {
        if (!ec) {
            std::make_shared<HttpSession>(std::move(socket), main_)->run();
        } else {
            LOG_ERROR("http accept error: {}", ec.message());
        }
        do_accept();
    });
}

}  // namespace gateway
