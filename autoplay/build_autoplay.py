#!/usr/bin/env python3
"""Inject the autopilot into your own copy of Age of War.

usage: build_autoplay.py age_of_war.swf [age_of_war_autoplay.swf]
"""
import ast, hashlib, os, struct, sys, zlib

EXPECTED = "d4ae4734842d9d874b009d9097fa9635d424df26128a1a22177126e8e869c4ac"

# ---------- tiny compiler: a subset of Python -> AVM1 bytecode ----------
BIN = {ast.Add: 0x47, ast.Sub: 0x0B, ast.Mult: 0x0C, ast.Div: 0x0D, ast.Mod: 0x3F}

def op(code, data=b""):
    return bytes([code]) + (struct.pack("<H", len(data)) + data if code >= 0x80 else b"")

def push(v):
    if v is None: d = b"\x03"
    elif isinstance(v, bool): d = b"\x05" + bytes([v])
    elif isinstance(v, int): d = b"\x07" + struct.pack("<i", v)
    elif isinstance(v, float):
        x = struct.pack("<d", v); d = b"\x06" + x[4:] + x[:4]
    else: d = b"\x00" + v.encode("latin1") + b"\0"
    return op(0x96, d)

def jump(code, n): return op(code, struct.pack("<h", n))

def ex(e):
    if isinstance(e, ast.Constant): return push(e.value)
    if isinstance(e, ast.Name): return push(e.id) + op(0x1C)
    if isinstance(e, ast.Attribute): return ex(e.value) + push(e.attr) + op(0x4E)
    if isinstance(e, ast.Subscript): return ex(e.value) + ex(e.slice) + op(0x4E)
    if isinstance(e, ast.BinOp): return ex(e.left) + ex(e.right) + op(BIN[type(e.op)])
    if isinstance(e, ast.UnaryOp):
        if isinstance(e.op, ast.Not): return ex(e.operand) + op(0x12)
        if isinstance(e.operand, ast.Constant): return push(-e.operand.value)
    if isinstance(e, ast.BoolOp):
        out = ex(e.values[-1])
        for v in reversed(e.values[:-1]):
            rest = op(0x17) + out
            out = ex(v) + op(0x4C) + (op(0x12) if isinstance(e.op, ast.And) else b"") + jump(0x9D, len(rest)) + rest
        return out
    if isinstance(e, ast.Compare) and len(e.ops) == 1:
        a, b, o = ex(e.left), ex(e.comparators[0]), type(e.ops[0])
        return a + b + {ast.Lt: op(0x48), ast.Gt: op(0x67), ast.LtE: op(0x67) + op(0x12),
                        ast.GtE: op(0x48) + op(0x12), ast.Eq: op(0x49), ast.NotEq: op(0x49) + op(0x12)}[o]
    if isinstance(e, ast.Call):
        if isinstance(e.func, ast.Name) and e.func.id == "int": return ex(e.args[0]) + op(0x18)
        args = b"".join(ex(a) for a in reversed(e.args)) + push(len(e.args))
        if isinstance(e.func, ast.Name): return args + push(e.func.id) + op(0x3D)
        return args + ex(e.func.value) + push(e.func.attr) + op(0x52)
    raise SyntaxError("line %d: unsupported %s" % (e.lineno, type(e).__name__))

def block(body): return b"".join(st(s) for s in body)

def st(s):
    if isinstance(s, ast.Assign):
        t = s.targets[0]
        if isinstance(t, ast.Name): return push(t.id) + ex(s.value) + op(0x3C)
        if isinstance(t, ast.Attribute): return ex(t.value) + push(t.attr) + ex(s.value) + op(0x4F)
    if isinstance(s, ast.Expr): return ex(s.value) + op(0x17)
    if isinstance(s, ast.Return): return (ex(s.value) if s.value else push(None)) + op(0x3E)
    if isinstance(s, ast.If):
        a, b = block(s.body), block(s.orelse)
        if b: a += jump(0x99, len(b))
        return ex(s.test) + op(0x12) + jump(0x9D, len(a)) + a + b
    if isinstance(s, ast.While):
        c, a = ex(s.test) + op(0x12), block(s.body)
        c += jump(0x9D, len(a) + 5)
        return c + a + jump(0x99, -(len(c) + len(a) + 5))
    if isinstance(s, ast.FunctionDef):
        p = [a.arg for a in s.args.args]; code = block(s.body)
        h = s.name.encode() + b"\0" + struct.pack("<H", len(p)) + b"".join(x.encode() + b"\0" for x in p)
        return op(0x9B, h + struct.pack("<H", len(code))) + code
    raise SyntaxError("line %d: unsupported statement" % s.lineno)

SETUP = b"".join([
    # _root.aw = clip that ticks every frame; _root.aw_lbl = on-screen status line
    block(ast.parse('_root.createEmptyMovieClip("aw", 6000)\n'
                    'a = _root.aw\na.on = True\na.taps = 0\na.user = False\na.playing = False\n'
                    '_root.createTextField("aw_lbl", 6001, 128, 72, 385, 18)\n'
                    '_root.aw_lbl.selectable = False\n').body),
    push("_root") + op(0x1C) + push("aw") + op(0x4E) + push("fmt")
        + push(True) + push(0x102040) + push(11) + push("_sans") + push(4) + push("TextFormat") + op(0x40) + op(0x4F),
    block(ast.parse("_root.aw.onEnterFrame = aw_tick").body),
])

def compile_bot(src):
    guard = block(ast.parse(src).body) + SETUP
    # frame 1 loops while loading, so only install once
    return ex(ast.parse("_root.aw", mode="eval").body) + jump(0x9D, len(guard)) + guard + b"\0"

# ---------- SWF patching ----------
def patch(raw, code):
    if raw[:3] == b"CWS": body = zlib.decompress(raw[8:])
    elif raw[:3] == b"FWS": body = raw[8:]
    else: raise SystemExit("not a Flash (SWF) file")
    p = (5 + 4 * (body[0] >> 3) + 7) // 8 + 4
    while True:  # insert before the first ShowFrame
        h, = struct.unpack("<H", body[p:p + 2]); n, k = h & 63, 2
        if n == 63: n, = struct.unpack("<I", body[p + 2:p + 6]); k = 6
        if h >> 6 == 1: break
        p += k + n
    tag = struct.pack("<HI", (12 << 6) | 63, len(code)) + code
    body = body[:p] + tag + body[p:]
    return b"CWS" + raw[3:4] + struct.pack("<I", len(body) + 8) + zlib.compress(body, 9)

if __name__ == "__main__":
    if len(sys.argv) < 2: raise SystemExit(__doc__)
    raw = open(sys.argv[1], "rb").read()
    if hashlib.sha256(raw).hexdigest() != EXPECTED:
        print("warning: this is not the exact SWF version the autopilot was tested on")
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "autopilot.py")).read()
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.splitext(sys.argv[1])[0] + "_autoplay.swf"
    open(out, "wb").write(patch(raw, compile_bot(src)))
    print("wrote", out)
