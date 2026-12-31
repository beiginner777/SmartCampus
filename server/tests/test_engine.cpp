#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "engine.h"
#include "gateway_client.h"

namespace {

class MockRpcClient : public mainnode::RpcClient {
public:
    void send_to(const std::string& conn_id, uint32_t msg_type, uint32_t seq,
                 const std::string& body) override {
        calls.push_back({conn_id, msg_type, seq, body});
    }
    struct Call {
        std::string conn_id;
        uint32_t msg_type;
        uint32_t seq;
        std::string body;
    };
    std::vector<Call> calls;
};

}  // namespace

// A3.1 验收：engine 能加载脚本、把消息分发给 Lua 的 __ProtocolMessageDispatch，Lua handler 调 send_to 下行。

TEST(EngineTest, DispatchRoutesToLuaHandler) {
    MockRpcClient rpc;
    mainnode::Context ctx;
    ctx.rpc = &rpc;

    mainnode::Engine engine("127.0.0.1:0", ENGINE_TEST_SCRIPT_DIR, ctx);
    engine.init_lua();

    engine.dispatch("conn-1", 100, 7, 0x9999, "{\"x\":1}");
    ASSERT_EQ(rpc.calls.size(), 1u);
    EXPECT_EQ(rpc.calls[0].conn_id, "conn-1");
    EXPECT_EQ(rpc.calls[0].msg_type, 0x8999u);
    EXPECT_EQ(rpc.calls[0].seq, 7u);
}

TEST(EngineTest, UnknownMsgTypeIsIgnored) {
    MockRpcClient rpc;
    mainnode::Context ctx;
    ctx.rpc = &rpc;

    mainnode::Engine engine("127.0.0.1:0", ENGINE_TEST_SCRIPT_DIR, ctx);
    engine.init_lua();

    engine.dispatch("conn-1", 100, 7, 0x1234, "{}");  // 无 handler
    EXPECT_EQ(rpc.calls.size(), 0u);
}
