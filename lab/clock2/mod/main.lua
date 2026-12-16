-- A second clock on the CPU's board: it drives a counter (a REG32 whose D is its Q plus 1, through
-- an ADD32), and the counter's rate is measured at several speeds of the second clock, first with
-- the board's own clock paused, then with it playing at MAX. Store: "results", "log", "done".
local function wait(n) for _ = 1, n do coroutine.yield() end end
local function waitsecs(s) local t = tl.time(); while tl.time() - t < s do wait(1) end end
local log = {}
local function say(...) local t = {} for i, v in ipairs({...}) do t[i] = tostring(v) end log[#log + 1] = table.concat(t, " ") end
local function rd(id, pin) local v = tl.sim.read(id, pin); return math.tointeger(v) or v end

local function main()
  wait(30)
  local cfg = tl.store.get("config") or {}
  local cpuclk
  local maxx, miny = 0, 1e9
  for _, p in ipairs(tl.board.parts()) do
    if p.kind == "clock" and not cpuclk then cpuclk = p.id end
    if p.x + (p.w or 1) > maxx then maxx = p.x + (p.w or 1) end
    if p.y < miny then miny = p.y end
  end
  say("cpu clock", cpuclk, "board right edge", maxx)
  local x, y = maxx + 20, miny
  local clk2 = tl.board.place("clock", x, y)
  local dial = tl.board.place("32-bit number dial", x, y + 12)
  local add = tl.board.chip("ADD32", x + 14, y + 6)
  local reg = tl.board.chip("reg32", x + 26, y + 6)
  say("placed", clk2, dial, add, reg)
  -- a second counter on the board's own clock, for the CPU's cycles a second
  local add1 = tl.board.chip("ADD32", x + 14, y + 20)
  local reg1 = tl.board.chip("reg32", x + 26, y + 20)
  wait(3)
  tl.sim.number(dial, 1)
  local w = {
    tl.board.wire(reg, "Q", add, "A"),
    tl.board.wire(dial, 0, add, "B"),
    tl.board.wire(add, "SUM", reg, "D"),
    tl.board.wire(clk2, 0, reg, "CLK"),
  }
  w[5] = tl.board.wire(reg1, "Q", add1, "A")
  w[6] = tl.board.wire(dial, 0, add1, "B")
  w[7] = tl.board.wire(add1, "SUM", reg1, "D")
  w[8] = tl.board.wire(cpuclk, 0, reg1, "CLK")
  for i = 1, 8 do say("wire", i, tostring(w[i])) end
  wait(5)
  tl.sim.clock("pause", cpuclk); tl.sim.clock("pause", clk2); wait(3)
  tl.sim.step(5, clk2); wait(5)
  say("after 5 steps of clock 2: reg", tostring(rd(reg)), "pin 2", tostring(rd(reg, 2)), "add pin 3", tostring(rd(add, 3)))
  local Q = cfg.qpin or 2

  local results = {}
  local function sample(label)
    local c0, n0, t0 = rd(reg1, Q), rd(reg, Q), tl.time()
    waitsecs(cfg.secs or 4)
    local c1, n1, t1 = rd(reg1, Q), rd(reg, Q), tl.time()
    local dt = t1 - t0
    local cpu, n = (c1 - c0) % 4294967296, (n1 - n0) % 4294967296
    results[#results + 1] = {label = label, cpu_hz = cpu / dt, clock2_hz = n / dt}
    say(("%s: CPU %.0f Hz, clock 2 %.1f Hz"):format(label, cpu / dt, n / dt))
  end
  for _, sp in ipairs(cfg.speeds or {3, 5, 7}) do
    tl.sim.speed(sp, clk2); tl.sim.clock("play", clk2); waitsecs(1)
    sample(("CPU paused, clock 2 speed %d"):format(sp))
    tl.sim.clock("pause", clk2); wait(2)
  end
  tl.sim.speed(9, cpuclk); tl.sim.clock("play", cpuclk); waitsecs(1)
  for round = 1, 2 do
    sample("CPU MAX, clock 2 paused")
    for _, sp in ipairs(cfg.load_speeds or {7, 8}) do
      tl.sim.speed(sp, clk2); tl.sim.clock("play", clk2); waitsecs(1)
      sample(("CPU MAX, clock 2 speed %d"):format(sp))
      tl.sim.clock("pause", clk2); wait(2)
    end
  end
  tl.sim.clock("pause", cpuclk)
  tl.store.set("results", results)
end
local co = coroutine.create(function()
  local ok, e = pcall(main)
  if not ok then log[#log + 1] = "error: " .. tostring(e) end
  tl.store.set("log", log); tl.store.set("done", true)
end)
tl.on("frame", function() if coroutine.status(co) ~= "dead" then coroutine.resume(co) end end)
