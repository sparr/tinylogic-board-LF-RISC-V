-- Runs iotest.s (../iotest.s; README.md) on the board and reads back its results. Config (store): "program"
-- (the words), "big", "cpuclk", "rst", "dial", "pix", "vec", "text" (part ids). Store: "log",
-- "results", "done".
local function wait(n) for _ = 1, n do coroutine.yield() end end
local function waitsecs(s) local t = tl.time(); while tl.time() - t < s do wait(1) end end
local log = {}
local function say(...) local t = {} for i, v in ipairs({...}) do t[i] = tostring(v) end log[#log + 1] = table.concat(t, " ") end
local function hex(v) v = math.tointeger(v); return v and ("%08X"):format(v & 0xFFFFFFFF) or "nil" end
local function dump(t, depth)
  depth = depth or 0
  if type(t) ~= "table" or depth > 2 then return tostring(t) end
  local o = {}
  for k, v in pairs(t) do o[#o + 1] = tostring(k) .. "=" .. dump(v, depth + 1) end
  table.sort(o)
  return "{" .. table.concat(o, ", ") .. "}"
end

local NAMES = {"D0 rtc", "D4 1kHz", "D8 touch", "E0", "E4", "E8", "EC", "F0 dial", "F4", "C0", "C4",
  "C8", "CC", "DC", "F8", "FC", "passes", "done mark"}

local function results(cfg)
  local r = tl.call("memory", {part = cfg.big, address = 0x10000, count = 18})
  return r and r.memory or {}
end

local function main()
  wait(30)
  local cfg = tl.store.get("config")
  tl.sim.clock("pause", cfg.cpuclk); wait(2)
  local ok, why = tl.call("memory", {part = cfg.big, address = 0, values = cfg.program})
  say("program written:", tostring(ok), tostring(why))
  local zeros = {} for i = 1, 18 do zeros[i] = 0 end
  tl.call("memory", {part = cfg.big, address = 0x10000, values = zeros})
  local back = tl.call("memory", {part = cfg.big, address = 0, count = 2})
  say("read back words 0, 1:", hex(back.memory[1]), hex(back.memory[2]))
  tl.sim.number(cfg.dial, 0xCAFE1234); wait(2)
  say("pixel screen part:", dump(tl.board.part(cfg.pix)))
  say("text screen part before:", dump(tl.sim.read(cfg.text)))
  tl.sim.number(cfg.rst, 1); tl.sim.set(cfg.rst, true); wait(2); tl.sim.step(4, cfg.cpuclk); wait(2)
  tl.sim.number(cfg.rst, 0); tl.sim.set(cfg.rst, false); wait(2)
  if cfg.step then
    for i = 1, cfg.step do
      tl.sim.step(1, cfg.cpuclk); wait(1)
      if i % 3 == 0 or i <= 6 then
        say(("step %d: PC %s INSTR %s IO_SCREEN %s"):format(i, hex(tl.sim.read(76)), hex(tl.sim.read(30)), hex(tl.sim.read(683))))
      end
    end
  end
  if cfg.msclk then tl.sim.clock("play", cfg.msclk) end
  tl.sim.speed(9, cfg.cpuclk); tl.sim.clock("play", cfg.cpuclk)
  waitsecs(2)
  local a, ta = results(cfg), tl.time()
  waitsecs(3)
  local b, tb = results(cfg), tl.time()
  if cfg.msreg then say("counter reg32 Q now", hex(tl.sim.read(cfg.msreg, 2)), "clock state", dump(tl.board.part(cfg.msclk) and tl.board.part(cfg.msclk).value)) end
  for _, p in ipairs(tl.board.parts("output")) do
    if p.bits == 32 then say("32-bit output while running", p.id, p.label, hex(tl.sim.read(p.id))) end
  end
  local bytes = tl.call("memory", {part = cfg.big, address = 0x40000, count = 1})
  say("memory op at 0x40000 (as if bytes):", bytes and hex(bytes.memory[1]))
  tl.sim.clock("pause", cfg.cpuclk); wait(3)
  local out = {}
  for i, n in ipairs(NAMES) do
    out[n] = {hex(a[i]), hex(b[i])}
    say(("%-10s %s  then %s"):format(n, hex(a[i]), hex(b[i])))
  end
  local dt = tb - ta
  say(("over %.2f s: 1 kHz counter +%d, loop passes +%d"):format(dt, (b[2] - a[2]) % 4294967296, (b[17] - a[17]) % 4294967296))
  for _, p in ipairs(tl.board.parts("output")) do
    if p.bits == 32 then say("32-bit output", p.id, p.label, hex(tl.sim.read(p.id))) end
  end
  say("text screen:", dump(tl.sim.read(cfg.text)))
  say("vector screen part:", dump(tl.board.part(cfg.vec)))
  local os_ = os and os.date and os.date("*t")
  if os_ then say("host time", os_.year, os_.month, os_.day, os_.hour, os_.min, os_.sec) end
  local pp = tl.board.part(cfg.pix)
  tl.camera.go(pp.x + pp.w / 2, pp.y + pp.h / 2, cfg.zoom or 6); wait(20)
  tl.store.set("results", out)
end
local co = coroutine.create(function()
  local ok, e = pcall(main)
  if not ok then log[#log + 1] = "error: " .. tostring(e) end
  tl.store.set("log", log); tl.store.set("done", true)
end)
tl.on("frame", function() if coroutine.status(co) ~= "dead" then coroutine.resume(co) end end)
