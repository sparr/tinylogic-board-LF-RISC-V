-- CMOS gate test (../../PLAN.md, next steps). Results go to the store: "log" (failures), "res".
-- 1. Pin names of the MOSFETs. 2. CMOS NOT, NAND, NOR, NAND3 built loose, truth tables.
-- 3. Chips CNOT, CNAND, CNAND3; EDFF from them on a clock, stepped, PATH card photographed ("shot").
-- 4. Tag scope: a chip with an internal tag pair ZZ, and a ZZ pair on the board.
-- Run with a TL_RUN_HOOK that names chips and photographs the clock card (not in this repository).
local function wait(n) for _ = 1, n do coroutine.yield() end end
local function secs(s) local t = tl.time() + s; while tl.time() < t do coroutine.yield() end end
local log, res = {}, {}
local function save() tl.store.set("log", log); tl.store.set("res", res) end
local function place(name, x, y)
    local id, why = tl.board.place(name, x, y)
    if not id then log[#log + 1] = ("place %s %d,%d: %s"):format(name, x, y, tostring(why)) end
    return id
end
local function wire(a, pa, b, pb)
    if not (a and b and pa and pb) then log[#log + 1] = ("wire skipped %s:%s-%s:%s"):format(a, pa, b, pb); return end
    local id, why = tl.board.wire(a, pa, b, pb)
    if not id then log[#log + 1] = ("wire %s:%s-%s:%s: %s"):format(a, pa, b, pb, tostring(why)) end
end
local function label(id, s) if id then tl.call("set", {part = id, label = s}) end end

-- pin number of a part's pin whose name contains pat (case ignored)
local function pin(id, pat)
    local p = tl.board.part(id)
    for i, q in ipairs(p and p.pins or {}) do
        if tostring(q.name):lower():find(pat, 1, true) then return q.pin or q.number or (i - 1) end
    end
    log[#log + 1] = ("no pin %s on %s"):format(pat, tostring(id))
end
-- a transistor at x, y: gate from input part g (pin 0), returns {id, top, bottom}
-- n-mosfet: drain on top (toward the output), source at the bottom (toward ground)
-- p-mosfet: source on top (toward power), drain at the bottom (toward the output)
local function fet(kind, x, y, g, gpin)
    local id = place(kind .. "-mosfet", x, y)
    wire(g, gpin or 0, id, pin(id, "gate"))
    if kind == "n" then return {id, pin(id, "drain"), pin(id, "source")} end
    return {id, pin(id, "source"), pin(id, "drain")}
end
local function top(t) return t[1], t[2] end
local function bot(t) return t[1], t[3] end
local function pwr(x, y) return place("power", x, y), 0 end
local function gnd(x, y) return place("ground", x, y), 0 end
local function join(a, pa, b, pb) wire(a, pa, b, pb) end

-- Gates. Inputs are toggles in a column at x0 (reading order gives A, B, C), output a bit light.
local function inputs(x0, y0, names)
    local t = {}
    for i, n in ipairs(names) do t[i] = place("toggle", x0, y0 + 6 * (i - 1)); label(t[i], n) end
    return t
end
local function out(x, y) local l = place("bit light", x, y); label(l, "RESULT"); return l end

local function g_not(x0, y0)
    local a = inputs(x0, y0, {"A"})
    local p = fet("p", x0 + 8, y0 - 4, a[1]); local n = fet("n", x0 + 8, y0 + 4, a[1])
    local P, pp = pwr(x0 + 9, y0 - 7); join(P, pp, top(p))
    local G, gp = gnd(x0 + 9, y0 + 9); join(G, gp, bot(n))
    local l = out(x0 + 16, y0 + 1); join(p[1], p[3], n[1], n[2]); join(n[1], n[2], l, 0)
    return {a[1], p[1], n[1], P, G, l}, a, l
end
local function g_nand(x0, y0, k)  -- k inputs: k p-mosfets in parallel, k n-mosfets in series
    local names = ({"A", "B", "C"})
    local a = inputs(x0, y0, {table.unpack(names, 1, k)})
    local parts = {}
    for _, t in ipairs(a) do parts[#parts + 1] = t end
    local l = out(x0 + 8 + 6 * k, y0); parts[#parts + 1] = l
    local ps, ns = {}, {}
    for i = 1, k do
        ps[i] = fet("p", x0 + 4 + 5 * i, y0 - 8, a[i])
        local P, pp = pwr(x0 + 5 + 5 * i, y0 - 11); join(P, pp, top(ps[i])); parts[#parts + 1] = P
        join(ps[i][1], ps[i][3], l, 0); parts[#parts + 1] = ps[i][1]
    end
    for i = 1, k do
        ns[i] = fet("n", x0 + 4, y0 + 2 + 5 * i, a[i]); parts[#parts + 1] = ns[i][1]
        if i == 1 then join(ns[i][1], ns[i][2], l, 0) else join(ns[i - 1][1], ns[i - 1][3], ns[i][1], ns[i][2]) end
    end
    local G, gp = gnd(x0 + 5, y0 + 6 + 5 * k); join(G, gp, bot(ns[k])); parts[#parts + 1] = G
    return parts, a, l
end
local function g_nor(x0, y0)  -- two p-mosfets in series, two n-mosfets in parallel
    local a = inputs(x0, y0, {"A", "B"})
    local l = out(x0 + 20, y0)
    local p1 = fet("p", x0 + 8, y0 - 12, a[1]); local p2 = fet("p", x0 + 8, y0 - 7, a[2])
    local P, pp = pwr(x0 + 9, y0 - 15); join(P, pp, top(p1))
    join(p1[1], p1[3], p2[1], p2[2]); join(p2[1], p2[3], l, 0)
    local n1 = fet("n", x0 + 8, y0 + 4, a[1]); local n2 = fet("n", x0 + 14, y0 + 4, a[2])
    join(n1[1], n1[2], l, 0); join(n2[1], n2[2], l, 0)
    local G1, g1 = gnd(x0 + 9, y0 + 8); join(G1, g1, bot(n1))
    local G2, g2 = gnd(x0 + 15, y0 + 8); join(G2, g2, bot(n2))
    return {a[1], a[2], l, p1[1], p2[1], n1[1], n2[1], P, G1, G2}, a, l
end
local function tt(name, a, l)
    local r = tl.sim.truth_table({inputs = a, outputs = {l}})
    res["tt_" .. name] = r and r.rows or "nil"
end

local enter_n = 0
local function make(name, ids)
    save()
    local r, why = tl.call("make_chip", {name = name, parts = ids})
    log[#log + 1] = "make_chip " .. name .. ": " .. tostring(r and r.open) .. " " .. tostring(why)
    tl.store.set("enter_name", name); enter_n = enter_n + 1; tl.store.set("enter_n", enter_n)
    secs(12)
    local info = tl.call("chip_info", {name = name})
    res["info_" .. name] = info and {remembers = info.remembers, inputs = info.inputs, outputs = info.outputs,
        transistors = info.transistors, pins = info.pins} or "no info"
end
local function shot(name) tl.camera.go(10, 8, 1); secs(0.5); save(); tl.store.set("shot", name); secs(6) end

-- Suite 2 (config {"suite": 2}, on the project suite 1 saved, which has CNAND and CNAND3): the EDFF made
-- into a chip CEDFF, benched on the clock. D changes before rising and before falling edges.
local function suite2()
    wait(30); tl.board.clear(); wait(2)
    local d = place("toggle", 0, 0); local c = place("toggle", 0, 4); label(d, "D"); label(c, "CLK")
    local n1 = place("CNAND", 12, 0); local n2 = place("CNAND", 20, 0); local n3 = place("CNAND3", 20, 8)
    local n4 = place("CNAND", 12, 8); local q = place("CNAND", 30, 0); local nq = place("CNAND", 30, 8)
    local l = place("bit light", 40, 0); label(l, "Q")
    wire(n4, 2, n1, 0); wire(n2, 2, n1, 1); wire(n1, 2, n2, 0); wire(c, 0, n2, 1)
    wire(n2, 2, n3, 0); wire(c, 0, n3, 1); wire(n4, 2, n3, 2); wire(n3, 3, n4, 0); wire(d, 0, n4, 1)
    wire(n2, 2, q, 0); wire(nq, 2, q, 1); wire(q, 2, nq, 0); wire(n3, 3, nq, 1); wire(q, 2, l, 0)
    make("CEDFF", {d, c, n1, n2, n3, n4, q, nq, l})
    tl.board.clear(); wait(2)
    local clk = place("clock", 0, 14); tl.sim.clock("pause", clk); secs(0.3)
    local dt = place("toggle", 0, 0)
    local f = place("CEDFF", 10, 0); wire(dt, 0, f, 0); wire(clk, 0, f, 1)
    local o = place("bit light", 20, 0); wire(f, 2, o, 0)
    local rows = {}
    -- the clock starts low: odd steps are rising edges, even steps falling
    for i, dv in ipairs({0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0}) do
        tl.sim.set(dt, dv == 1); secs(0.1)
        tl.sim.step(1, clk); secs(0.25)
        rows[#rows + 1] = ("D %d CLK %s Q %s"):format(dv, tostring(tl.sim.read(clk, 0)), tostring(tl.sim.read(f, 2)))
    end
    res.cedff = rows; save()
    shot("cmos_cedff")
    tl.store.set("done", true)
end

local co = coroutine.create(function()
    if tl.store.get("suite") == 2 then return suite2() end
    wait(30)
    -- 1. pin names
    tl.board.clear(); wait(2)
    for _, k in ipairs({"n-mosfet", "p-mosfet", "power", "ground"}) do
        local id = place(k, 0, 0); res["part_" .. k] = tl.board.part(id); tl.board.clear(); wait(2)
    end
    save()
    -- 2. loose gates and truth tables
    local _, a, l = g_not(0, 20); tt("NOT", a, l)
    _, a, l = g_nand(30, 20, 2); tt("NAND", a, l)
    _, a, l = g_nor(70, 20); tt("NOR", a, l)
    _, a, l = g_nand(0, 60, 3); tt("NAND3", a, l)
    res.map_gates = tl.call("map", {}); save()
    -- 3. chips, then the EDFF from them
    tl.board.clear(); wait(2); make("CNOT", (g_not(0, 20)))
    tl.board.clear(); wait(2); make("CNAND", (g_nand(0, 20, 2)))
    tl.board.clear(); wait(2); make("CNAND3", (g_nand(0, 20, 3)))
    tl.board.clear(); wait(2)
    for _, n in ipairs({"CNOT", "CNAND", "CNAND3"}) do
        local id = place(n, 0, 0); res["chip_" .. n] = tl.board.part(id)
        local ins, outs = {}, {}
        local p = tl.board.part(id)
        local nin = #(p and p.pins or {}) - 1
        for i = 1, nin do ins[i] = place("toggle", -10, 4 * (i - 1)); wire(ins[i], 0, id, i - 1) end
        local o = place("bit light", 10, 0); wire(id, nin, o, 0)
        tt("chip_" .. n, ins, o)
        tl.board.clear(); wait(2)
    end
    save()
    local clk = place("clock", 0, 14); tl.sim.clock("pause", clk); secs(0.3)
    local d = place("toggle", 0, 0)
    local n1 = place("CNAND", 12, 0); local n2 = place("CNAND", 20, 0); local n3 = place("CNAND3", 20, 8)
    local n4 = place("CNAND", 12, 8); local q = place("CNAND", 30, 0); local nq = place("CNAND", 30, 8)
    wire(n4, 2, n1, 0); wire(n2, 2, n1, 1); wire(n1, 2, n2, 0); wire(clk, 0, n2, 1)
    wire(n2, 2, n3, 0); wire(clk, 0, n3, 1); wire(n4, 2, n3, 2); wire(n3, 3, n4, 0); wire(d, 0, n4, 1)
    wire(n2, 2, q, 0); wire(nq, 2, q, 1); wire(q, 2, nq, 0); wire(n3, 3, nq, 1)
    local rows = {}
    for i, dv in ipairs({0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1}) do
        tl.sim.set(d, dv == 1); secs(0.1)
        tl.sim.step(1, clk); secs(0.25)
        rows[#rows + 1] = ("D %d CLK %s Q %s"):format(dv, tostring(tl.sim.read(clk, 0)), tostring(tl.sim.read(q, 2)))
    end
    res.edff = rows; save()
    shot("cmos_edff")
    -- 4. tag scope
    tl.board.clear(); wait(2)
    local ti = place("toggle", 0, 0); label(ti, "IN")
    local t1 = place("tag", 6, 0); label(t1, "ZZ"); wire(ti, 0, t1, 0)
    local t2 = place("tag", 6, 6); label(t2, "ZZ")
    local lo = place("bit light", 14, 6); label(lo, "OUT"); wire(t2, 0, lo, 0)
    make("TAGT", {ti, t1, t2, lo})
    tl.board.clear(); wait(2)
    local c = place("TAGT", 10, 0)
    local a1 = place("toggle", 0, 0); wire(a1, 0, c, 0)
    local l1 = place("bit light", 20, 0); wire(c, 1, l1, 0)
    local a2 = place("toggle", 0, 10); local z1 = place("tag", 6, 10); label(z1, "ZZ"); wire(a2, 0, z1, 0)
    local z2 = place("tag", 12, 16); label(z2, "ZZ")
    local l2 = place("bit light", 20, 16); wire(z2, 0, l2, 0)
    local trows = {}
    for _, v in ipairs({{0, 0}, {1, 0}, {0, 1}, {1, 1}}) do
        tl.sim.set(a1, v[1] == 1); tl.sim.set(a2, v[2] == 1); secs(0.3)
        trows[#trows + 1] = ("chip_in %d board_tag_in %d -> chip_out %s board_tag_out %s"):format(
            v[1], v[2], tostring(tl.sim.read(l1)), tostring(tl.sim.read(l2)))
    end
    res.tags = trows; save()
    tl.store.set("done", true)
end)
tl.on("frame", function()
    if not co or coroutine.status(co) == "dead" then return end
    local ok, err = coroutine.resume(co)
    if not ok then log[#log + 1] = "co: " .. tostring(err); save(); tl.store.set("done", true); co = nil end
end)
