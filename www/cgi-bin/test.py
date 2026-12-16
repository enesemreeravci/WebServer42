#!/usr/bin/env python3
import os
import sys
from datetime import datetime

method = os.environ.get("REQUEST_METHOD", "UNKNOWN")
query = os.environ.get("QUERY_STRING", "")
content_length = int(os.environ.get("CONTENT_LENGTH", "0") or "0")
body = sys.stdin.read(content_length) if content_length > 0 else ""

print("Content-Type: text/plain\r")
print("\r")
print("=== WebServer42 CGI Diagnostics ===")
print(f"Timestamp      : {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
print(f"REQUEST_METHOD : {method}")
print(f"QUERY_STRING   : {query if query else '(empty)'}")
print(f"CONTENT_LENGTH : {content_length}")
print(f"STDIN BODY     : {body if body else '(empty)'}")
print(f"SERVER_PROTOCOL: {os.environ.get('SERVER_PROTOCOL', 'HTTP/1.1')}")
