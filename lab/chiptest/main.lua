-- Tests the guide's chips in the open project (a copy). For each chip: places it on a cleared board,
-- a toggle or number dial on each input and a bit light or number screen on each output (by pin width),
-- and checks the outputs, by pin name, against the expected function. Results go to the store:
-- "lib" (the project's chip library), "res" per chip, "log", "done".
local function wait(n) for _ = 1, n do coroutine.yield() end end
local log, res = {}, {}
local function save() tl.store.set("log", log); tl.store.set("res", res) end
local M8, M32 = 0xFF, 0xFFFFFFFF
local function g1(f) return function(v) return {OUT = f(v.A, v.B, v.C, v.D)} end end
local function add(w) local m = (1 << w) - 1
  return function(v) local t = v.A + v.B + (v.CI or 0); return {SUM = t & m, CO = (t >> w) & 1} end end
local function notw(m) return function(v) return {["/A"] = (~v.A) & m, OUT = (~v.A) & m} end end
local function mux2(v) return {OUT = (v.S == 1) and v.I1 or v.I0} end
local EXP = {
  NOT = g1(function(a) return 1 - a end),
  NAND = g1(function(a, b) return 1 - (a & b) end),
  NAND3 = g1(function(a, b, c) return 1 - (a & b & c) end),
  AOI21 = g1(function(a, b, c) return 1 - ((a & b) | c) end),
  AOI22 = g1(function(a, b, c, d) return 1 - ((a & b) | (c & d)) end),
  NOR = g1(function(a, b) return 1 - (a | b) end),
  NOR3 = g1(function(a, b, c) return 1 - (a | b | c) end),
  OAI21 = g1(function(a, b, c) return 1 - ((a | b) & c) end),
  OAI22 = g1(function(a, b, c, d) return 1 - ((a | b) & (c | d)) end),
  AND = g1(function(a, b) return a & b end),
  AND3 = g1(function(a, b, c) return a & b & c end),
  OR3 = g1(function(a, b, c) return a | b | c end),
  OR = g1(function(a, b) return a | b end),
  XOR = g1(function(a, b) return a ~ b end),
  XNOR = g1(function(a, b) return 1 - (a ~ b) end),
  ADDHALF = function(v) return {SUM = v.A ~ v.B, CO = v.A & v.B} end,
  ADD1 = add(1), ADD8 = add(8), ADD32 = add(32),
  NOT8 = notw(M8), NOT32 = notw(M32),
  SUB32 = function(v)
    local t = v.A + ((~v.B) & M32) + 1 - (v.BI or 0)
    local co = (t >> 32) & 1
    return {DIF = t & M32, BO = 1 - co, ["/BO"] = co, CO = co}
  end,
  MUX2 = mux2, MUX2X8 = mux2, MUX2X32 = mux2,
  MUX4X32 = function(v) local s = (v.S1 or 0) * 2 + (v.S0 or 0); return {OUT = v["I" .. s]} end,
}
local ORDER = {"NOT","NAND","NAND3","AOI21","AOI22","NOR","NOR3","OAI21","OAI22","AND","AND3","OR3","OR","XOR","XNOR",
  "ADDHALF","ADD1","ADD8","ADD32","NOT8","NOT32","SUB32","MUX2","MUX2X8","MUX2X32","MUX4X32"}

local seed = 12345
local function rnd(bits) -- deterministic LCG
  local v = 0
  for _ = 1, (bits + 15) // 16 do seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF; v = (v << 16) | ((seed >> 8) & 0xFFFF) end
  return v & ((1 << bits) - 1)
end
local function vectors(ins)
  local total = 0
  for _, p in ipairs(ins) do total = total + p.bits end
  local out = {}
  if total <= 6 then
    for v = 0, (1 << total) - 1 do
      local vec, sh = {}, total
      for _, p in ipairs(ins) do sh = sh - p.bits; vec[p.name] = (v >> sh) & ((1 << p.bits) - 1) end
      out[#out + 1] = vec
    end
    return out
  end
  local edges = {function(b) return 0 end, function(b) return (1 << b) - 1 end,
    function(b) return 0x5555555555555555 & ((1 << b) - 1) end, function(b) return 0xAAAAAAAAAAAAAAAA & ((1 << b) - 1) end, function(b) return 1 end}
  for _, e in ipairs(edges) do for _, e2 in ipairs(edges) do
    local vec, k = {}, 0
    for _, p in ipairs(ins) do k = k + 1; vec[p.name] = (k % 2 == 1) and e(p.bits) or e2(p.bits) end
    out[#out + 1] = vec
  end end
  for _ = 1, 24 do local vec = {}; for _, p in ipairs(ins) do vec[p.name] = rnd(p.bits) end; out[#out + 1] = vec end
  return out
end
local function readv(id) local v = tl.sim.read(id); if v == true then return 1 elseif v == false or v == nil then return 0 end; return math.tointeger(v) or v end
local function settle(outs)
  local last, same = nil, 0
  for _ = 1, 200 do
    wait(1)
    local cur = {}
    for _, o in ipairs(outs) do cur[#cur + 1] = tostring(readv(o.id)) end
    local s = table.concat(cur, ",")
    if s == last then same = same + 1; if same >= 3 then return end else same = 0; last = s end
  end
end

local function main()
  wait(30)
  local lib = tl.call("library"); tl.store.set("lib", lib)
  local names = {}
  for _, c in ipairs(lib or {}) do if c.name then names[c.name:upper()] = c.name end end
  for _, key in ipairs(ORDER) do
    (function()
      local r = {}; res[key] = r
      local name = names[key]
      if not name then r.err = "not in library"; return end
      r.libname = name
      tl.board.clear(); wait(2)
      local info = tl.call("chip_info", {name = name})
      local id, why = tl.board.chip(name, 14, 0)
      if not id then r.err = "place: " .. tostring(why); return end
      local part = tl.board.part(id)
      local ins, outs = {}, {}
      for i, q in ipairs(info.pins) do
        local pp = part.pins[i]
        local p = {name = pp.name, pin = q.pin, bits = pp.bits or 1}
        if q.name == "in" then ins[#ins + 1] = p else outs[#outs + 1] = p end
      end
      local desc = {}
      for _, p in ipairs(ins) do desc[#desc + 1] = p.name .. (p.bits > 1 and ("[" .. p.bits .. "]") or "") end
      desc[#desc + 1] = "->"
      for _, p in ipairs(outs) do desc[#desc + 1] = p.name .. (p.bits > 1 and ("[" .. p.bits .. "]") or "") end
      r.pins = table.concat(desc, " ")
      local y = 0
      for _, p in ipairs(ins) do
        p.id = tl.board.place(p.bits == 1 and "toggle" or (p.bits .. "-bit number dial"), 0, y)
        tl.board.wire(p.id, 0, id, p.pin); y = y + 4
      end
      y = 0
      for _, p in ipairs(outs) do
        p.id = tl.board.place(p.bits == 1 and "bit light" or (p.bits .. "-bit number screen"), 34, y)
        tl.board.wire(id, p.pin, p.id, 0); y = y + 4
      end
      local f = EXP[key]
      local bad, n = {}, 0
      for _, vec in ipairs(vectors(ins)) do
        for _, p in ipairs(ins) do
          if p.bits == 1 then tl.sim.set(p.id, vec[p.name] == 1) else tl.sim.number(p.id, vec[p.name]) end
        end
        settle(outs)
        local e = f(vec)
        n = n + 1
        local ok, parts = true, {}
        for _, p in ipairs(outs) do
          local got, want = readv(p.id), e[p.name]
          if type(got) == "number" then got = got & ((1 << p.bits) - 1) end
          if want == nil then r.unknown = (r.unknown or "") .. p.name .. " "; ok = false
          elseif got ~= want then ok = false end
          parts[#parts + 1] = ("%s=%X/%s"):format(p.name, type(got) == "number" and got or -1, want and ("%X"):format(want) or "?")
        end
        if not ok and #bad < 6 then
          local iv = {}
          for _, p in ipairs(ins) do iv[#iv + 1] = ("%s=%X"):format(p.name, vec[p.name]) end
          bad[#bad + 1] = table.concat(iv, " ") .. " : " .. table.concat(parts, " ")
        end
        if not ok then r.fails = (r.fails or 0) + 1 end
      end
      r.vectors = n; r.bad = bad; r.ok = (r.fails or 0) == 0
    end)()
    save()
  end
  save(); tl.store.set("done", true)
end
local co = coroutine.create(function()
  local ok, e = pcall(main)
  if not ok then log[#log + 1] = "error: " .. tostring(e); save(); tl.store.set("done", true) end
end)
tl.on("frame", function() if coroutine.status(co) ~= "dead" then coroutine.resume(co) end end)
