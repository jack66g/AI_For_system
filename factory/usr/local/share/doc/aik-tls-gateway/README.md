# aik-tls-gateway

出厂默认禁用。网关监听 `127.0.0.1:8443`，验证客户端证书，再把请求转发给
`127.0.0.1:8761` 上的 AIKernel API。API 继续校验请求携带的 Bearer 凭据。

在开始使用前，从受信任的证书签发流程取得以下文件，放在 `/etc/aikernel/tls/`。

| 文件 | 用途 |
|---|---|
| `server.crt` | 网关证书，包含客户端连接地址对应的 SAN |
| `server.key` | 网关证书配对的私钥，由 root 保管，权限为 `0600` |
| `ca.crt` | 签发获准接入的客户端证书的 CA |

配置文件就位后，使用 `sudo systemctl start aik-tls-gateway` 启动。
`journalctl -u aik-tls-gateway` 可查看证书加载和监听状态。
使用已签发的客户端证书访问 `/healthz` 验证握手，访问 API 路由时还需提供 API 凭据。

监听地址、后端地址和证书目录在服务中分别由 `AIK_TLS_GATEWAY_LISTEN`、
`AIK_TLS_GATEWAY_BACKEND` 和 `AIK_TLS_DIR` 设置。部署时通过 systemd drop-in 管理自定义配置。
