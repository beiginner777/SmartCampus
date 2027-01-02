#include "logic.h"

#include "logic_worker.h"
#include "tcp_server.h"
#include "logger.h"

#include <cstdint>
#include <functional>
#include <utility>

namespace gateway {

Logic::Logic(TcpServer& tcp, common::RedisPool& redis, common::JwtCfg jwt_cfg, int worker_count,
             MainClient& main, AgentClient& agent)
    : auth_(tcp, redis, jwt_cfg), main_(main), agent_(agent) {
    for (int i = 0; i < worker_count; ++i) {
        workers_.push_back(std::make_unique<LogicWorker>(this));
    }
}

Logic::~Logic() = default;

void Logic::post_message(SessionPtr session, common::Packet pkt) {
    // 按 session 指针哈希路由，保证同一连接的消息在同一个 worker 串行处理
    size_t idx = std::hash<const void*>()(session.get()) % workers_.size();
    workers_[idx]->post(LogicWorker::Task{std::move(session), std::move(pkt)});
}

void Logic::dispatch(SessionPtr session, common::Packet pkt) {
    uint16_t mt = pkt.msg_type;
    if (mt == static_cast<uint16_t>(common::MsgType::kPositionReportReq) ||
        mt == static_cast<uint16_t>(common::MsgType::kBroadcastReq)) {
        // 坐标上报 / 附近广播 → 转发 agent（位置相关软状态）
        LOG_INFO("转发消息给agent节点：{}", pkt.body.c_str());
        agent_.forward(session->remote(), session->uid(), pkt.seq, mt, pkt.body);
    } else if (mt == static_cast<uint16_t>(common::MsgType::kAuthReq) ||
               mt == static_cast<uint16_t>(common::MsgType::kHeartbeatReq) ||
               mt == static_cast<uint16_t>(common::MsgType::kLogoutReq)) {
        auth_.handle_packet(session, pkt);  // 鉴权/心跳逻辑在本地处理，登出暂留（后续迁移到main）
    } else {
        // 其余消息转发给 main
        LOG_INFO("转发TCP消息给main节点：{}", pkt.body.c_str());
        main_.forward(session->remote(), session->uid(), pkt.seq, mt, pkt.body);
    }
}

void Logic::handle_disconnect(SessionPtr session, const std::string& reason) {
    uint32_t uid = session->uid();
    if (uid != 0) {
        // 通知 agent 下线（agent 清索引 + 广播 USER_LEAVE）
        agent_.forward(session->remote(), uid, 0,
                       static_cast<uint16_t>(common::MsgType::kUserOffline), "");
    }
}

}  // namespace gateway
