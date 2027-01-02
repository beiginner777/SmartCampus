#!/usr/bin/env python3
"""bot_1 收到广播后，自动和广播者建立会话并回复 helo。"""
import json
import socket
import struct
import time
import urllib.error
import urllib.request

GW_HOST = "127.0.0.1"
GW_PORT = 9000
AUTH_PORT = 8080

AUTH_REQ = 0x0006
POSITION_REPORT_REQ = 0x0007
BROADCAST_PUSH = 0x8024
CHAT_SEND_REQ = 0x0020
CHAT_SEND_RESP = 0x8020
CHAT_MESSAGE_PUSH = 0x8021

STUDENT1_UID = 27  # 广播者 uid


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


def send_chat(sock, seq, to_uid, content):
    body = json.dumps({
        "to_uid": to_uid,
        "thread_id": 0,  # 首次，服务端查/建会话
        "client_msg_id": f"cli_{int(time.time() * 1000)}",
        "content": content,
        "msg_type": 0
    }).encode()
    sock.sendall(encode(CHAT_SEND_REQ, seq, body))
    return seq + 1


def main():
    info = login("bot_1")
    if info.get("code") != 0:
        print(f"登录失败: {info}")
        return

    sock = socket.create_connection((GW_HOST, GW_PORT), timeout=10)
    sock.sendall(encode(AUTH_REQ, 1, json.dumps({"token": info["token"]}).encode()))
    sock.settimeout(0.5)
    print(f"bot_1(uid={info['uid']}) 已登录，等待广播...")

    # 上报坐标（进入 AOI，才能收到附近广播）
    sock.sendall(encode(POSITION_REPORT_REQ, 2,
                        json.dumps({"lat": 23.116600, "lng": 113.335400}).encode()))
    print("已上报坐标")

    seq = 3
    buf = b""
    replied = False
    deadline = time.time() + 120  # 等 2 分钟
    while time.time() < deadline:
        try:
            data = sock.recv(4096)
            if not data:
                print("[连接断开]")
                break
            buf += data
            packets, buf = decode_stream(buf)
            for mt, _, bd in packets:
                if mt == BROADCAST_PUSH:
                    obj = json.loads(bd)
                    from_uid = obj.get("from_uid")
                    print(f"[收到广播] from_uid={from_uid} content={obj.get('content')}")
                    if from_uid == STUDENT1_UID and not replied:
                        seq = send_chat(sock, seq, from_uid, "helo")
                        replied = True
                        print(f"[已回复] 向 uid={from_uid} 发送 helo")
                elif mt == CHAT_SEND_RESP:
                    print(f"[ACK] {bd.decode()}")
                elif mt == CHAT_MESSAGE_PUSH:
                    obj = json.loads(bd)
                    print(f"[收到消息] from_uid={obj.get('from_uid')} content={obj.get('content')}")
        except socket.timeout:
            pass
        except OSError:
            break

    sock.close()


if __name__ == "__main__":
    main()
