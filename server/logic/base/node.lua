-- 服务间节点拓扑（RPC 路由）：节点名 → gRPC 地址
-- 由引擎启动时加载，C++ 据此建立 RpcClient 各节点的 Stub。
-- 注意：host 用可连接地址（127.0.0.1），监听地址各节点固定 0.0.0.0。
NODES = {
    main     = { host = "127.0.0.1", port = 9002 },
    agent    = { host = "127.0.0.1", port = 9003 },
    worker   = { host = "127.0.0.1", port = 9004 },
    resource = { host = "127.0.0.1", port = 9005 },  -- 占位：OSS 直传签发，后续启用
}
