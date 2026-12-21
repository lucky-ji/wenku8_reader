# SPDX-License-Identifier: LicenseRef-MITNC-1.0
"""Provide a disposable HTTPS login and cookie-protected payload on loopback."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import ssl
import sys


class LoginFixture(BaseHTTPRequestHandler):
    def reply(self, nStatus, baBody, **oHeaders):
        self.send_response(nStatus)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(baBody)))
        for strName, strValue in oHeaders.items():
            self.send_header(strName.replace("_", "-"), strValue)
        self.end_headers()
        self.wfile.write(baBody)

    def do_GET(self):
        if self.path == "/login.php":
            self.reply(200, b"""<form id="fixture-form" method="post" action="/fixture-sign-in">
<input type="hidden" name="fixture" value="local"><button type="submit">Sign in</button></form>""")
        elif self.path == "/protected":
            bSigned = "wenku8_fixture=active" in self.headers.get("Cookie", "").split("; ")
            self.reply(200 if bSigned else 401, b"authorized" if bSigned else b"sign-in required")
        else:
            self.reply(404, b"not found")

    def do_POST(self):
        nLength = int(self.headers.get("Content-Length", 0))
        if self.path != "/fixture-sign-in" or nLength != 13 or self.rfile.read(nLength) != b"fixture=local":
            self.reply(400, b"bad login form")
            return
        self.reply(200, b"<p>Signed in</p>", Set_Cookie="wenku8_fixture=active; Secure; HttpOnly; Max-Age=600; Path=/")


pServer = ThreadingHTTPServer(("127.0.0.1", 0), LoginFixture)
oTls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
oTls.load_cert_chain(sys.argv[1], sys.argv[2])
pServer.socket = oTls.wrap_socket(pServer.socket, server_side=True)
Path(sys.argv[3]).write_text(str(pServer.server_port), encoding="ascii")
pServer.serve_forever()
