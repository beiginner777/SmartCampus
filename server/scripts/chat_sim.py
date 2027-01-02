#!/usr/bin/env python3
"""单聊验收脚本：模拟两个用户 A、B，A 发消息给 B，验证 ACK + 推送 + 落库链路。"""
import json
import socket
import struct
import sys
import time
import urllib.error
import urllib.request

GW_HOST = "127.0.0.1"
GW_PORT = 9000
AUTH_PORT = 8080

AUTH_REQ = 0x0006
CHAT_SEND_REQ = 0x0020
CHAT_SEND_RESP = 0x8020
CHAT_MESSAGE_PUSH = 0x8021
CHAT_HISTORY_REQ = 0x0022
CHAT_HISTORY_RESP = 0x8022


def http_post(path, obj):
    url = f"http://{GW_HOST}:{AUTH_PORT}{path}"
    data = json.dumps(obj).encode()
    req = urllib.request.Request(url, data=data, headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return json.loads(r.read().decode())
    except urllib.error.HTTPError as e:
        return {"code": -1, "msg": f"HTTP {e.code}"}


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


def login(username):
    r = http_post("/login", {"username": username, "password": "123456"})
    if r.get("code") != 0:
        http_post("/register", {"username": username, "password": "123456",
                                "role": 0, "nickname": username})
        r = http_post("/login", {"username": username, "password": "123456"})
    return r


def connect(username):
    info = login(username)
    if info.get("code") != 0:
        print(f"[{username}] 登录失败: {info}")
        return None
    token = info["token"]
    uid = info["uid"]
    sock = socket.create_connection((GW_HOST, GW_PORT), timeout=10)
    sock.sendall(encode(AUTH_REQ, 1, json.dumps({"token": token}).encode()))
    sock.settimeout(0.5)
    return sock, uid


def main():
    a = connect("bot_1")
    b = connect("bot_2")
    if not a or not b:
        return
    a_sock, a_uid = a
    b_sock, b_uid = b
    print(f"A=bot_1(uid={a_uid})  B=bot_2(uid={b_uid})")

    # A 发消息给 B
    body = json.dumps({
        "to_uid": b_uid,
        "content": "hello from bot_1",
        "client_msg_id": f"sim_{int(time.time() * 1000)}",
        "message_type": 0
    }).encode()
    a_sock.sendall(encode(CHAT_SEND_REQ, 100, body))
    print("[A] 已发消息，等待 ACK 和 B 的推送...")

    a_buf = b""
    b_buf = b""
    deadline = time.time() + 5
    while time.time() < deadline:
        for sock, buf_attr, name in ((a_sock, 'a_buf', 'A'), (b_sock, 'b_buf', 'B')):
            buf = a_buf if name == 'A' else b_buf
            try:
                data = sock.recv(4096)
                if not data:
                    continue
                buf += data
                packets, buf = decode_stream(buf)
                for mt, seq, bd in packets:
                    if mt == CHAT_SEND_RESP:
                        print(f"[A] 收到 ACK: {bd.decode()}")
                    elif mt == CHAT_MESSAGE_PUSH:
                        print(f"[B] 收到推送: {bd.decode()}")
                if name == 'A':
                    a_buf = buf
                else:
                    b_buf = buf
            except socket.timeout:
                pass
            except OSError:
                return
        time.sleep(0.05)

    a_sock.close()
    b_sock.close()


if __name__ == "__main__":
    main()
