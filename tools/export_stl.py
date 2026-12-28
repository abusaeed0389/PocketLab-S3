#!/usr/bin/env python3
"""Fallback STL exporter for the subset of OpenSCAD used by pocketlab_case.scad.
Prefer real OpenSCAD (F6, then F7). This exists so the shipped STLs are generated
from the .scad source on machines without OpenSCAD."""
import math, re, struct, sys, json, pathlib
import numpy as np
from scipy.spatial import ConvexHull
sys.setrecursionlimit(100000)
EPS = 1e-5

# ---------------- parser ----------------
TOK = re.compile(r'\s+|//[^\n]*|(?P<num>\d+\.?\d*)|(?P<str>"[^"]*")|(?P<id>\$?[A-Za-z_]\w*)|(?P<op>==|[-+*/=(){}\[\];,])')
def tokenize(s):
    out, i = [], 0
    while i < len(s):
        m = TOK.match(s, i)
        if not m: raise SyntaxError(f"bad character at {i}: {s[i:i+20]!r}")
        i = m.end()
        if m.lastgroup: out.append((m.lastgroup, m.group()))
    return out + [("eof", "")]

class P:
    def __init__(s, t): s.t, s.i = t, 0
    def peek(s, k=0): return s.t[s.i+k][1]
    def next(s): s.i += 1; return s.t[s.i-1]
    def eat(s, v):
        if s.peek() != v: raise SyntaxError(f"expected {v!r}, got {s.peek()!r} (token {s.i})")
        s.next()
    def expr(s): 
        a = s.add()
        while s.peek() == "==": s.next(); a = ("bin", "==", a, s.add())
        return a
    def add(s):
        a = s.mul()
        while s.peek() in ("+", "-"): op = s.next()[1]; a = ("bin", op, a, s.mul())
        return a
    def mul(s):
        a = s.unary()
        while s.peek() in ("*", "/"): op = s.next()[1]; a = ("bin", op, a, s.unary())
        return a
    def unary(s):
        if s.peek() == "-": s.next(); return ("neg", s.unary())
        kind, v = s.next()
        if kind == "num": a = ("lit", float(v))
        elif kind == "str": a = ("lit", v[1:-1])
        elif kind == "id": a = ("var", v)
        elif v == "(": a = s.expr(); s.eat(")")
        elif v == "[":
            items = []
            while s.peek() != "]":
                items.append(s.expr())
                if s.peek() == ",": s.next()
            s.eat("]"); a = ("vec", items)
        else: raise SyntaxError(f"unexpected {v!r}")
        while s.peek() == "[": s.next(); a = ("idx", a, s.expr()); s.eat("]")
        return a
    def args(s):
        s.eat("("); out = []
        while s.peek() != ")":
            name = None
            if s.t[s.i][0] == "id" and s.peek(1) == "=": name = s.next()[1]; s.next()
            out.append((name, s.expr()))
            if s.peek() == ",": s.next()
        s.eat(")"); return out
    def stmt(s):
        v = s.peek()
        if v == ";": s.next(); return ("block", [])
        if v == "{":
            s.next(); body = []
            while s.peek() != "}": body.append(s.stmt())
            s.next(); return ("block", body)
        if v == "module":
            s.next(); name = s.next()[1]; s.eat("("); params = []
            while s.peek() != ")":
                params.append(s.next()[1])
                if s.peek() == ",": s.next()
            s.eat(")"); return ("module", name, params, s.stmt())
        if s.peek(1) == "=":
            name = s.next()[1]; s.next(); e = s.expr(); s.eat(";"); return ("assign", name, e)
        name = s.next()[1]; a = s.args()
        child = s.stmt()
        if name == "if": return ("if", a[0][1], child)
        return ("call", name, a, child)

# ---------------- geometry ----------------
class Poly:
    __slots__ = ("v", "n", "w")
    def __init__(s, v, n=None, w=None):
        s.v = v
        if n is None:
            n = np.zeros(3)
            for i in range(1, len(v)-1): n = n + np.cross(v[i]-v[0], v[i+1]-v[0])
            n = n / np.linalg.norm(n); w = float(n @ v[0])
        s.n, s.w = n, w
    def flip(s): return Poly(s.v[::-1], -s.n, -s.w)

def split(n, w, poly, cf, cb, f, b):
    d = np.array(poly.v) @ n - w
    t = [1 if x > EPS else 2 if x < -EPS else 0 for x in d]
    k = 0
    for x in t: k |= x
    if k == 0: (cf if n @ poly.n > 0 else cb).append(poly)
    elif k == 1: f.append(poly)
    elif k == 2: b.append(poly)
    else:
        fv, bv = [], []
        for i in range(len(poly.v)):
            j = (i+1) % len(poly.v); vi, vj = poly.v[i], poly.v[j]
            if t[i] != 2: fv.append(vi)
            if t[i] != 1: bv.append(vi)
            if t[i] | t[j] == 3:
                v = vi + (vj-vi) * (-d[i] / (d[j]-d[i])); fv.append(v); bv.append(v)
        if len(fv) >= 3: f.append(Poly(fv, poly.n, poly.w))
        if len(bv) >= 3: b.append(Poly(bv, poly.n, poly.w))

class Node:
    def __init__(s, polys=None):
        s.n = None; s.w = 0; s.front = s.back = None; s.polys = []
        if polys: s.build(polys)
    def build(s, polys):
        stack = [(s, polys)]
        while stack:
            node, ps = stack.pop()
            if node.n is None:   # pick the candidate plane that cuts the fewest polygons
                cand = ps[::max(1, len(ps)//12)][:12]
                V = np.array([v for q in ps for v in q.v])
                starts = np.cumsum([0] + [len(q.v) for q in ps[:-1]])
                def cost(c):
                    d = V @ c.n - c.w
                    hi = np.maximum.reduceat(d, starts) > EPS; lo = np.minimum.reduceat(d, starts) < -EPS
                    return 8*int((hi & lo).sum()) + abs(int((hi & ~lo).sum()) - int((lo & ~hi).sum()))
                best = min(cand, key=cost); node.n, node.w = best.n, best.w
            f, b = [], []
            for p in ps: split(node.n, node.w, p, node.polys, node.polys, f, b)
            if f:
                node.front = node.front or Node(); stack.append((node.front, f))
            if b:
                node.back = node.back or Node(); stack.append((node.back, b))
    def nodes(s):
        st = [s]
        while st:
            n = st.pop(); yield n
            st += [c for c in (n.front, n.back) if c]
    def invert(s):
        for n in s.nodes():
            n.polys = [p.flip() for p in n.polys]; n.n, n.w = -n.n, -n.w
            n.front, n.back = n.back, n.front
    def clip(s, polys):
        if s.n is None: return list(polys)
        f, b = [], []
        for p in polys: split(s.n, s.w, p, f, b, f, b)
        if s.front: f = s.front.clip(f)
        b = s.back.clip(b) if s.back else []
        return f + b
    def clip_to(s, o):
        for n in s.nodes(): n.polys = o.clip(n.polys)
    def all(s): return [p for n in s.nodes() for p in n.polys]

def bbox(ps):
    v = np.array([x for p in ps for x in p.v]); return v.min(0), v.max(0)
def apart(a, b):
    a0, a1 = bbox(a); b0, b1 = bbox(b); return bool((a1 < b0-1e-3).any() or (b1 < a0-1e-3).any())

def union(x, y):
    if not x: return y
    if not y: return x
    if apart(x, y): return x + y
    a, b = Node(x), Node(y)
    a.clip_to(b); b.clip_to(a); b.invert(); b.clip_to(a); b.invert()
    a.build(b.all() or a.polys[:1]); return a.all()

def subtract(x, y):
    if not x or not y or apart(x, y): return x
    a, b = Node(x), Node(y)
    a.invert(); a.clip_to(b); b.clip_to(a); b.invert(); b.clip_to(a); b.invert()
    rest = b.all()
    if rest: a.build(rest)
    a.invert(); return a.all()

def hull_of(points):
    pts = np.array(points); h = ConvexHull(pts)
    groups = {}
    for simp, eq in zip(h.simplices, h.equations):
        groups.setdefault(tuple(np.round(eq, 6)), set()).update(simp.tolist())
    out = []
    for eq, idx in groups.items():
        n = np.array(eq[:3]); n /= np.linalg.norm(n)
        v = pts[list(idx)]; c = v.mean(0)
        u = v[0]-c; u /= np.linalg.norm(u); w = np.cross(n, u)
        order = np.argsort([math.atan2((p-c) @ w, (p-c) @ u) for p in v])
        out.append(Poly([v[i] for i in order], n, float(n @ c)))
    return out

def cube(size, center):
    s = np.array(size, float); o = -s/2 if center else np.zeros(3)
    return hull_of([o + s*np.array([i, j, k]) for i in (0, 1) for j in (0, 1) for k in (0, 1)])

def cyl(h, r1, r2, center, fn):
    z0 = -h/2 if center else 0
    pts = []
    for r, z in ((r1, z0), (r2, z0+h)):
        for i in range(fn):
            a = 2*math.pi*i/fn; pts.append(np.array([r*math.cos(a), r*math.sin(a), z]))
    return hull_of(pts)

def transform(polys, M, t):
    flip = np.linalg.det(M) < 0
    out = []
    for p in polys:
        v = [M @ x + t for x in p.v]
        out.append(Poly(v[::-1] if flip else v))
    return out

# ---------------- evaluator ----------------
class Scad:
    def __init__(s, path, overrides):
        p = P(tokenize(pathlib.Path(path).read_text()))
        s.mods, s.top, s.env = {}, [], {}
        while p.peek() != "":
            st = p.stmt()
            if st[0] == "module": s.mods[st[1]] = st
            elif st[0] == "assign": s.env[st[1]] = overrides.get(st[1], None) if st[1] in overrides else s.ev(st[2], s.env)
            else: s.top.append(st)
    def ev(s, e, env):
        k = e[0]
        if k == "lit": return e[1]
        if k == "var": return env[e[1]]
        if k == "vec": return [s.ev(x, env) for x in e[1]]
        if k == "idx": return s.ev(e[1], env)[int(s.ev(e[2], env))]
        if k == "neg": return -s.ev(e[1], env)
        a, b = s.ev(e[2], env), s.ev(e[3], env)
        return {"+": lambda: a+b, "-": lambda: a-b, "*": lambda: a*b, "/": lambda: a/b, "==": lambda: a == b}[e[1]]()
    def run(s, st, env, kids):
        """returns a list of polygon lists (one per object)"""
        k = st[0]
        if k == "block":
            out = []
            for x in st[1]: out += s.run(x, env, kids)
            return out
        if k == "if": return s.run(st[2], env, kids) if s.ev(st[1], env) else []
        _, name, args, child = st
        if name == "for":
            var, seq = args[0]; out = []
            for v in s.ev(seq, env): out += s.run(child, {**env, var: v}, kids)
            return out
        if name == "children": return kids() if kids else []
        a = [s.ev(v, env) for n, v in args if n is None]
        kw = {n: s.ev(v, env) for n, v in args if n}
        sub = lambda: s.run(child, env, kids)
        if name in s.mods:
            _, _, params, body = s.mods[name]
            local = {**s.env, **dict(zip(params, a)), **kw}
            return s.run(body, local, sub)
        if name == "cube": return [cube(a[0], kw.get("center", 0))]
        if name == "cylinder":
            r = kw.get("r", kw.get("d", 2)/2)
            r1 = kw.get("r1", kw["d1"]/2 if "d1" in kw else r); r2 = kw.get("r2", kw["d2"]/2 if "d2" in kw else r)
            return [cyl(kw["h"], r1, r2, kw.get("center", 0), int(s.env["$fn"]))]
        objs = sub()
        if name in ("union", "color"): 
            if name == "color": return objs
            r = []
            for o in objs: r = union(r, o)
            return [r]
        if name == "difference":
            if not objs: return []
            first = s.run(child[1][0], env, kids) if child[0] == "block" else objs[:1]
            base, cut = [], objs[len(first):]
            for o in first: base = union(base, o)
            for o in cut: base = subtract(base, o)
            return [base]
        if name == "hull": return [hull_of([v for o in objs for p in o for v in p.v])]
        if name == "translate": return [transform(o, np.eye(3), np.array(a[0], float)) for o in objs]
        if name == "rotate":
            rx, ry, rz = [math.radians(x) for x in a[0]]
            c, n = math.cos, math.sin
            X = np.array([[1,0,0],[0,c(rx),-n(rx)],[0,n(rx),c(rx)]]); Y = np.array([[c(ry),0,n(ry)],[0,1,0],[-n(ry),0,c(ry)]])
            Z = np.array([[c(rz),-n(rz),0],[n(rz),c(rz),0],[0,0,1]])
            return [transform(o, Z @ Y @ X, np.zeros(3)) for o in objs]
        raise NameError(f"unsupported: {name}")
    def module(s, name):
        r = []
        for o in s.run(("call", name, [], ("block", [])), s.env, None): r = union(r, o)
        return r

# ---------------- mesh ----------------
def triangulate(polys):
    """weld vertices, repair T-junctions, fan from centroid"""
    keys, verts = {}, []
    def vid(p):
        k = tuple(np.round(p, 3))
        if k not in keys: keys[k] = len(verts); verts.append(np.array(k, float))
        return keys[k]
    faces = []
    for p in polys:
        f = [vid(v) for v in p.v]
        f = [x for i, x in enumerate(f) if x != f[i-1]]
        if len(f) >= 3: faces.append(f)
    V = np.array(verts)
    tris = []
    for f in faces:
        ring = []
        for i, a in enumerate(f):
            b = f[(i+1) % len(f)]; d = V[b]-V[a]; L = d @ d
            t = (V - V[a]) @ d / L
            dist = np.linalg.norm(V - V[a] - np.outer(t, d), axis=1)
            on = np.where((dist < 2e-3) & (t > 1e-6) & (t < 1-1e-6))[0]
            ring += [a] + sorted(on.tolist(), key=lambda j: t[j])
        if len(ring) == 3: tris.append(ring); continue
        c = len(verts); verts.append(V[ring].mean(0))
        tris += [[c, ring[i], ring[(i+1) % len(ring)]] for i in range(len(ring))]
    return np.array(verts), tris

def check(tris):
    edges = {}
    for t in tris:
        for i in range(3):
            e = (t[i], t[(i+1) % 3]); edges[e] = edges.get(e, 0) + 1
    return sum(abs(n - edges.get((b, a), 0)) for (a, b), n in edges.items())

def volume(V, tris):
    return sum(np.dot(V[a], np.cross(V[b], V[c])) for a, b, c in tris) / 6

def write_stl(path, V, tris):
    with open(path, "wb") as f:
        f.write(b"PocketLab S3".ljust(80, b" ") + struct.pack("<I", len(tris)))
        for t in tris:
            a, b, c = V[t]; n = np.cross(b-a, c-a); L = np.linalg.norm(n); n = n/L if L else n
            f.write(struct.pack("<12fH", *n, *a, *b, *c, 0))

if __name__ == "__main__":
    root = pathlib.Path(__file__).resolve().parent.parent
    sc = Scad(root/"enclosure/pocketlab_case.scad", {})
    E = sc.env
    mesh = {}
    for name in ["front_case", "back_cover", "button_parts"]:
        polys = sc.module(name)
        if name == "front_case":   # print orientation, same as the .scad
            polys = transform(polys, np.diag([1.0, -1, -1]), np.array([0, 0, E["D"]]))
        V, T = triangulate(polys)
        bad = check(T)
        if bad:
            E2 = {}
            for t in T:
                for i in range(3): E2[(t[i], t[(i+1)%3])] = E2.get((t[i], t[(i+1)%3]), 0) + 1
            for (a,b),n in E2.items():
                if n != E2.get((b,a),0): print("   open", V[a].round(3), V[b].round(3), n, E2.get((b,a),0))
        write_stl(root/f"enclosure/stl/{name}.stl", V, T)
        lo, hi = V.min(0), V.max(0)
        print(f"{name:13s} triangles={len(T):6d} open_edges={bad} size={np.round(hi-lo,2).tolist()} volume={volume(V,T)/1000:.1f}cm3")
    # meshes for the browser viewer, in assembly coordinates
    groups = ["front_case", "back_cover", "ghost_pcb", "ghost_module", "ghost_usb", "ghost_headers", "ghost_display",
              "ghost_btnboard", "ghost_switches", "ghost_caps", "ghost_led", "ghost_irtx", "ghost_irrx", "ghost_buzzer", "ghost_screws"]
    for g in groups:
        V, T = triangulate(sc.module(g))
        mesh[g] = [round(float(x), 2) for t in T for i in t for x in V[i]]
    meta = {k: E[k] for k in ["D", "front_t", "disp_pos", "win_w", "win_h", "win_dx", "win_dy", "disp_mod_t", "dpad_pos", "dpad_pitch", "led_pos", "cap_d"]}
    (root/"tools/meshes_v1.json").write_text(json.dumps({"meta": meta, "mesh": mesh}, separators=(",", ":")))
