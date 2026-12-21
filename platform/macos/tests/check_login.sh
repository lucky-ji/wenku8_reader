#!/bin/bash
# SPDX-License-Identifier: LicenseRef-MITNC-1.0
set -euo pipefail

strTest="$1"
strScripts=$(cd "$(dirname "$0")" && pwd)
strTemp=$(mktemp -d)
strKeychain=/Library/Keychains/System.keychain
strFingerprint=
nServer=
cleanup()
{
    if [[ -n "$nServer" ]]
    then
        kill "$nServer" 2>/dev/null || true
    fi
    if [[ -n "$strFingerprint" ]]
    then
        sudo security delete-certificate -Z "$strFingerprint" "$strKeychain" || true
    fi
    rm -rf "$strTemp"
}
trap cleanup EXIT

cat > "$strTemp/ca.cnf" <<'EOF'
[req]
prompt = no
distinguished_name = dn
x509_extensions = ca
[dn]
CN = Wenku8 local CI CA
[ca]
basicConstraints = critical,CA:TRUE,pathlen:0
keyUsage = critical,keyCertSign,cRLSign
EOF
openssl req -x509 -newkey rsa:2048 -nodes -sha256 -days 1 -config "$strTemp/ca.cnf" \
    -keyout "$strTemp/ca.key" -out "$strTemp/ca.pem"
openssl req -new -newkey rsa:2048 -nodes -subj "/CN=127.0.0.1" \
    -keyout "$strTemp/server.key" -out "$strTemp/server.csr"
printf 'subjectAltName = IP:127.0.0.1\nextendedKeyUsage = serverAuth\n' > "$strTemp/server.ext"
openssl x509 -req -sha256 -days 1 -in "$strTemp/server.csr" \
    -CA "$strTemp/ca.pem" -CAkey "$strTemp/ca.key" -CAcreateserial \
    -extfile "$strTemp/server.ext" -out "$strTemp/server.pem"
sudo security add-trusted-cert -d -r trustRoot -k "$strKeychain" "$strTemp/ca.pem"
strFingerprint=$(openssl x509 -in "$strTemp/ca.pem" -noout -fingerprint -sha1 | cut -d= -f2 | tr -d :)

python3 "$strScripts/login_fixture.py" "$strTemp/server.pem" "$strTemp/server.key" "$strTemp/port" &
nServer=$!
for nWait in {1..30}
do
    [[ -s "$strTemp/port" ]] && break
    kill -0 "$nServer"
    sleep 0.2
done
strOrigin="https://127.0.0.1:$(cat "$strTemp/port")"
curl --fail --silent --show-error --cacert "$strTemp/ca.pem" "$strOrigin/login.php" >/dev/null
"$strTest" "$strOrigin" login "$strTemp/profile"
"$strTest" "$strOrigin" restore-empty "$strTemp/other-profile"
"$strTest" "$strOrigin" login "$strTemp/other-profile"
"$strTest" "$strOrigin" reset "$strTemp/other-profile"
"$strTest" "$strOrigin" restore "$strTemp/profile"
"$strTest" "$strOrigin" reset "$strTemp/profile"
