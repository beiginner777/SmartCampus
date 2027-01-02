#!/usr/bin/env python3
"""bot_1 交互式聊天客户端：登录后终端输入发消息给 student1，接收 student1 的消息。"""
import json
import socket
import struct
import sys
import threading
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

STUDENT1_UID = 27  # student1 的 uid（硬编码，测试用）

sock = None
seq = 1
thread_id = 0  # 会话 id，首次 0，之后用 ACK 回的缓存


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


def recv_loop(sock):
    """接收线程：处理 student1 的推送 + 自己的 ACK"""
    global thread_id
    buf = b""
    while True:
        try:
            data = sock.recv(4096)
            if not data:
                print("\n[连接断开]")
                break
            buf += data
            packets, buf = decode_stream(buf)
            for mt, _, bd in packets:
                if mt == CHAT_SEND_RESP:
                    obj = json.loads(bd)
                    if obj.get("code") == 0:
                        thread_id = obj.get("thread_id", thread_id)  # 缓存会话 id
                        print(f"\n[ACK] 发送成功 msg_id={obj.get('msg_id')} ts={obj.get('ts')}")
                    else:
                        print(f"\n[ACK] 发送失败 code={obj.get('code')} msg={obj.get('msg')}")
                    print("> ", end="", flush=True)
                elif mt == CHAT_MESSAGE_PUSH:
                    obj = json.loads(bd)
                    print(f"\n[student1] {obj.get('content')}")
                    print("> ", end="", flush=True)
        except socket.timeout:
            continue
        except OSError:
            break


def send_loop():
    """发送主线程：终端输入，发给 student1"""
    global seq, thread_id
    while True:
        try:
            content = input("> ")
        except (EOFError, KeyboardInterrupt):
            print("\n退出")
            break
        if not content.strip():
            continue
        body = json.dumps({
            "to_uid": STUDENT1_UID,
            "thread_id": thread_id,
            "client_msg_id": f"cli_{int(time.time() * 1000)}_{seq}",
            "content": content,
            "msg_type": 0
        }).encode()
        sock.sendall(encode(CHAT_SEND_REQ, seq, body))
        seq += 1


def main():
    global sock
    info = login("bot_1")
    if info.get("code") != 0:
        print(f"登录失败: {info}")
        return
    sock = socket.create_connection((GW_HOST, GW_PORT), timeout=10)
    sock.sendall(encode(AUTH_REQ, 1, json.dumps({"token": info["token"]}).encode()))
    sock.settimeout(0.3)
    print(f"bot_1(uid={info['uid']}) 已登录，向 student1(uid={STUDENT1_UID}) 发消息，Ctrl+D/Ctrl+C 退出")

    recv_thread = threading.Thread(target=recv_loop, args=(sock,), daemon=True)
    recv_thread.start()
    send_loop()
    sock.close()


if __name__ == "__main__":
    main()
