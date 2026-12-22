#!/usr/bin/env python3
import os
import urllib.parse

qs = os.environ.get("QUERY_STRING", "")
params = urllib.parse.parse_qs(qs)

try:
    a = float(params.get("a", [0])[0])
    b = float(params.get("b", [0])[0])
    op = params.get("op", ["add"])[0]
    if op == "add":
        res = a + b
    elif op == "sub":
        res = a - b
    elif op == "mul":
        res = a * b
    elif op == "div":
        res = a / b if b != 0 else "Division by zero"
    else:
        res = "Unknown op"
except ValueError:
    res = "Invalid input"

body = f"<h1>Result: {res}</h1>"
print("Content-Type: text/html\r")
print(f"Content-Length: {len(body)}\r")
print("\r")
print(body, end="")