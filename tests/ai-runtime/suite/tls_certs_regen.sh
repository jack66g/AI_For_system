#!/bin/sh
# tls_certs_regen.sh —— W78 test_tls_srv.c 的一次性测试证书生成器
# 用法: sh tls_certs_regen.sh [输出头文件路径]
#   缺省输出 <脚本目录>/.tls-certs/tls_test_certs.h（已被 .gitignore 忽略）。
# 每次运行生成新的 30 天自签测试证书；私钥只落在临时目录和输出头文件，
# 不进入 git。umask 077：目录 0700、头文件 0600。
# 构建时由 tests/ai-runtime/suite/Makefile 调用；不要提交生成物。
set -e

here=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
out=${1:-"$here/.tls-certs/tls_test_certs.h"}

command -v openssl >/dev/null 2>&1 || {
	echo "tls_certs_regen.sh: openssl not found in PATH (required to generate test certs)" >&2
	exit 1
}

umask 077
outdir=$(dirname "$out")
mkdir -p "$outdir"
out=$(CDPATH= cd -- "$outdir" && pwd)/$(basename "$out")

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cd "$tmp"

printf 'subjectAltName=IP:127.0.0.1,DNS:localhost\nextendedKeyUsage=serverAuth\nkeyUsage=digitalSignature\n' > san.ext
printf 'extendedKeyUsage=clientAuth\nkeyUsage=digitalSignature\n' > cli.ext

openssl ecparam -name prime256v1 -genkey -noout -out ca.key
openssl req -x509 -new -key ca.key -sha256 -days 30 -subj "/CN=AIKernel Test CA" -out ca.crt 2>/dev/null
openssl ecparam -name prime256v1 -genkey -noout -out server.key
openssl req -new -key server.key -subj "/CN=ai-test-server" -out server.csr 2>/dev/null
openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial -days 30 -sha256 -extfile san.ext -out server.crt 2>/dev/null
openssl ecparam -name prime256v1 -genkey -noout -out client.key
openssl req -new -key client.key -subj "/CN=ai-test-client" -out client.csr 2>/dev/null
openssl x509 -req -in client.csr -CA ca.crt -CAkey ca.key -CAcreateserial -days 30 -sha256 -extfile cli.ext -out client.crt 2>/dev/null
openssl ecparam -name prime256v1 -genkey -noout -out rogue-ca.key
openssl req -x509 -new -key rogue-ca.key -sha256 -days 30 -subj "/CN=Rogue CA" -out rogue-ca.crt 2>/dev/null
openssl ecparam -name prime256v1 -genkey -noout -out rogue-client.key
openssl req -new -key rogue-client.key -subj "/CN=rogue-client" -out rogue-client.csr 2>/dev/null
openssl x509 -req -in rogue-client.csr -CA rogue-ca.crt -CAkey rogue-ca.key -CAcreateserial -days 30 -sha256 -extfile cli.ext -out rogue-client.crt 2>/dev/null
openssl genrsa -out rsa2048.key 2048 2>/dev/null
openssl genrsa -aes-256-cbc -passout pass:test123 -out rsa2048-enc.key 2048 2>/dev/null

emit() {
	printf 'static const char %s[] =\n' "$1"
	awk '{ printf "\t\"%s\\n\"\n", $0 }' "$2"
	printf '\t;\n\n'
}

{
	echo '/* 一次性测试证书（tls_certs_regen.sh 运行时生成，含私钥，勿提交）'
	echo ' * 仅回环测试用；由构建按需生成，不随源码入库。 */'
	echo '#ifndef AIK_TLS_TEST_CERTS_H'
	echo '#define AIK_TLS_TEST_CERTS_H'
	emit TEST_CA_CRT ca.crt
	emit TEST_SERVER_CRT server.crt
	emit TEST_SERVER_KEY server.key
	emit TEST_CLIENT_CRT client.crt
	emit TEST_CLIENT_KEY client.key
	emit TEST_ROGUE_CA_CRT rogue-ca.crt
	emit TEST_ROGUE_CLIENT_CRT rogue-client.crt
	emit TEST_ROGUE_CLIENT_KEY rogue-client.key
	emit TEST_RSA2048_KEY rsa2048.key
	emit TEST_RSA2048_ENC_KEY rsa2048-enc.key
	echo '#endif /* AIK_TLS_TEST_CERTS_H */'
} > "$out"
chmod 600 "$out"

echo "OK -> $out"
