#!/usr/bin/env python3
"""bot_2 发送一条附近广播（内容 i m bot_2，坐标 116.322866,22.980467）。"""
import json
import socket
import struct
import time
import urllib.error
import urllib.request
import asyncio

GW_HOST = "127.0.0.1"
GW_PORT = 9000
AUTH_PORT = 8080

AUTH_REQ = 0x0006
POSITION_REPORT_REQ = 0x0007
BROADCAST_REQ = 0x0023
BROADCAST_RESP = 0x8023


def http_post(path, obj):
    url = f"http://{GW_HOST}:{AUTH_PORT}{path}"
    data = json.dumps(obj).encode()
    req = urllib.request.Request(url, data=data, headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return json.loads(r.read().decode())
    except urllib.error.HTTPError as e:
        return {"code": -1, "msg": f"HTTP {e.code}"}


def login(username):
    return http_post("/login", {"username": username, "password": "123456"})


def encode(msg_type, seq, body: bytes) -> bytes:
    return struct.pack(">IHI", len(body), msg_type, seq) + body


def decode_stream(buf: bytes):
    packets = []
    while len(buf) >= 10:
        length, msg_type, seq = struct.unpack(">IHI", buf[:10])
        if len(buf) < 10 + length:
            break
        packets.append((msg_type, seq, buf[10:10 + length]))
        buf = buf[10 + length:]
    return packets, buf


async def main():
    info = login("bot_2")
    if info.get("code") != 0:
        print(f"登录失败: {info}")
        return

    sock = socket.create_connection((GW_HOST, GW_PORT), timeout=10)
    sock.sendall(encode(AUTH_REQ, 1, json.dumps({"token": info["token"]}).encode()))
    sock.settimeout(1)
    print(f"bot_2(uid={info['uid']}) 已登录")

    for i in range(0, 5):
        await asyncio.sleep(3, result=None)
        # 上报坐标（建立 AOI 索引，客户端才能在地图显示广播）
        sock.sendall(encode(POSITION_REPORT_REQ, 2,
                            json.dumps({"lat": 22.980467, "lng": 116.322866}).encode()))

    print("已上报坐标")

    # 发附近广播
    body = json.dumps({
        "client_bc_id": f"bc_{int(time.time() * 1000)}",
        "content": "i m bot_2",
        "tags": [],
        "lng": 116.322866,
        "lat": 22.980467,
        "btype": 0
    }).encode()
    sock.sendall(encode(BROADCAST_REQ, 2, body))
    print("已发广播，等待 ACK...")

    # 收 ACK
    buf = b""
    deadline = time.time() + 3
    while time.time() < deadline:
        try:
            data = sock.recv(4096)
            if data:
                buf += data
                packets, buf = decode_stream(buf)
                for mt, _, bd in packets:
                    if mt == BROADCAST_RESP:
                        print(f"收到广播 ACK: {bd.decode()}")
        except socket.timeout:
            pass

    while True:
        await asyncio.sleep(3, result=None)
        # 上报坐标（建立 AOI 索引，客户端才能在地图显示广播）
        sock.sendall(encode(POSITION_REPORT_REQ, 2,

                            json.dumps({"lat": 22.980467, "lng": 116.322866}).encode()))

    sock.close()


if __name__ == "__main__":
    asyncio.run(main())
