#!/usr/bin/env python3
"""附近广播验收脚本：A、B 上报坐标进入 AOI，A 发广播，B 收到；含敏感词被拒。"""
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
BROADCAST_REQ = 0x0023
BROADCAST_RESP = 0x8023
BROADCAST_PUSH = 0x8024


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
    sock = socket.create_connection((GW_HOST, GW_PORT), timeout=10)
    sock.sendall(encode(AUTH_REQ, 1, json.dumps({"token": info["token"]}).encode()))
    sock.settimeout(0.5)
    return sock, info["uid"]


def report(sock, uid, lat, lng):
    body = json.dumps({"lat": lat, "lng": lng}).encode()
    sock.sendall(encode(POSITION_REPORT_REQ, 2, body))


def main():
    a = connect("bot_1")
    b = connect("bot_2")
    if not a or not b:
        return
    a_sock, a_uid = a
    b_sock, b_uid = b
    print(f"A=bot_1(uid={a_uid})  B=bot_2(uid={b_uid})")

    # A、B 上报相近坐标（进入同一 AOI 邻域）
    report(a_sock, a_uid, 23.116600, 113.335400)
    report(b_sock, b_uid, 23.116650, 113.335470)
    time.sleep(1)  # 等坐标索引建立

    # A 发正常广播
    a_sock.sendall(encode(BROADCAST_REQ, 100,
                          json.dumps({"content": "大家好", "broadcast_type": 0}).encode()))
    print("[A] 已发正常广播，等待 ACK 和 B 的推送...")

    a_buf = b""
    b_buf = b""
    deadline = time.time() + 4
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
                    if mt == BROADCAST_RESP:
                        print(f"[A] 收到广播 ACK: {bd.decode()}")
                    elif mt == BROADCAST_PUSH:
                        print(f"[B] 收到广播推送: {bd.decode()}")
                if name == 'A':
                    a_buf = buf
                else:
                    b_buf = buf
            except socket.timeout:
                pass
            except OSError:
                return
        time.sleep(0.05)

    # A 发敏感词广播（应被拒）
    a_sock.sendall(encode(BROADCAST_REQ, 101,
                          json.dumps({"content": "lua_hot_update_test", "broadcast_type": 0}).encode()))
    print("[A] 已发敏感词广播（应被拒）...")
    a_buf = b""
    deadline = time.time() + 3
    while time.time() < deadline:
        try:
            data = a_sock.recv(4096)
            if data:
                a_buf += data
                packets, a_buf = decode_stream(a_buf)
                for mt, seq, bd in packets:
                    if mt == BROADCAST_RESP:
                        print(f"[A] 敏感词广播 ACK: {bd.decode()}")
        except socket.timeout:
            pass
        except OSError:
            break
        time.sleep(0.05)

    a_sock.close()
    b_sock.close()


if __name__ == "__main__":
    main()
