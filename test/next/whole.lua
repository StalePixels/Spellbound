-- A whole game by the commands of the menu, from the start room to the last spell. The script moves
-- the knight between rooms and keeps his strength and magic up; all else is done as a player does it.
local G = ...
local tape = io.open(os.getenv("SPELL_TAPE"), "rb"):read("a")
local function object(n, field) return tape:byte(73188 + 0x9A1D - 0x6680 + 8 * n + field + 1) end
local X, CARRIED, WORN, HELD, PEOPLE_AT, THINGS_AT = 72, 80, 85, 90, 130, 154
local EXITS = 79
local function room() return G.rd("more", 0) end
local function list(at, n) local t = {} for i = 0, (n or 5) - 1 do local v = G.rd("game", at + i); if v ~= 0 then t[#t + 1] = v end end return t end
local function index(t, v) for i, w in ipairs(t) do if v == w then return i - 1 end end error("no " .. v .. " in a list") end
local function has(t, v) for _, w in ipairs(t) do if v == w then return true end end return false end
local function strong() G.wr("game", 0, 100); G.wr("game", 3, 100) end
local function go(to, column, row)
    strong()
    if room() ~= to then
        local at, old = EXITS + 2 * room(), nil
        old = G.rd("more", at)
        G.wr("more", at, to); G.wr("game", X, 1)
        local t = 0
        local from = room()
        while room() == from do G.wait(1); t = t + 1; if t > 200 then error("no way to " .. to) end end
        G.wr("more", at, old)
        G.wait(12)
    end
    G.wr("game", X, 8 * column, 8 * ((row or 22) - 3))
    G.wait(6)
end
-- The line of a command on the menu, by the rules of docs/map.md.
local function command(n)
    local c, w = list(CARRIED), list(WORN)
    local kind, more = 0, 0
    for _, t in ipairs(c) do kind = kind | object(t, 0); more = more | object(t, 1) end
    local there = {true, true, true, true, true, has(c, 7), room() ~= 0 and has(c, 6), has(c, 48), kind & 32 ~= 0, more & 0xE0 ~= 0,
        true, kind & 64 ~= 0, more & 8 ~= 0 or #w > 0, room() == 0, room() % 8 == 1}
    assert(there[n + 1], "command " .. n .. " is not there")
    local line = 0
    for i = 1, n do if there[i] then line = line + 1 end end
    strong()
    G.fire(); G.wait(25); G.choose(line); G.wait(15)
end
local function yes() G.choose(0); G.wait(15) end
local function back() for _ = 1, 3 do G.fire(); G.wait(25) end end   -- a message, and what comes after
local function settle() G.fire(); G.wait(45) end
local function thing(n) return THINGS_AT + 3 * n end
local function pick(n)
    local a = thing(n)
    go(G.rd("game", a), G.rd("game", a + 1), G.rd("game", a + 2))
    command(0); yes(); settle()
    assert(has(list(CARRIED), n), "did not pick up " .. n)
end
local function drop(n) command(1); G.choose(index(list(CARRIED), n)); G.wait(15); yes(); G.wait(20) end
local function wear(n)
    command(12); G.choose(0); G.wait(15); G.choose(index(list(CARRIED), n)); G.wait(15); yes(); settle()
    assert(has(list(WORN), n), "does not wear " .. n)
end
local function here(who)
    G.wr("game", PEOPLE_AT + 3 * who, room())
    local t = {}
    for i = 0, 7 do
        if i ~= who and i ~= 0 and G.rd("game", PEOPLE_AT + 3 * i) == room() then G.wr("game", PEOPLE_AT + 3 * i, 30) end
        if G.rd("game", PEOPLE_AT + 3 * i) == room() then t[#t + 1] = i end
    end
    return index(t, who)
end
local function give(n, who)
    local w = here(who)
    command(3); G.choose(index(list(CARRIED), n)); G.wait(15); G.choose(w); G.wait(15); yes(); settle()
    assert(has(list(HELD + 5 * who), n), who .. " did not get " .. n)
end
local function take(n, who)
    local w = here(who)
    command(2); G.choose(w); G.wait(15); G.choose(index(list(HELD + 5 * who), n)); G.wait(15); yes(); settle()
    assert(has(list(CARRIED), n), "did not take " .. n)
end
local function cast(n, bit)
    command(10); G.choose(n); G.wait(15); yes(); G.wait(110); settle()
    assert(G.rd("more", 5) & bit ~= 0, "spell " .. n .. " did not work")
    G.log("spell " .. n)
end

G.play()
drop(43); settle()
pick(47); wear(47); pick(32); wear(32)
pick(33); go(1, 8); cast(1, 2); G.snap(); drop(33); settle()
go(42, 10); cast(2, 4); G.snap()
G.wr("more", 11, 47)                        -- the first five minutes are over
pick(46); pick(19); cast(3, 8); drop(46); settle(); drop(19); settle()
pick(10); pick(11); go(20, 14); give(10, 2); give(11, 2)
pick(7); go(20, 14)                         -- the wand, to command Florin
-- Florin sleeps at the start: wake up, then help.
for _, order in ipairs({1, 3}) do
    local w = here(2)
    command(5); G.choose(w); G.wait(15); G.choose(order); G.wait(15); yes(); settle()
end
G.wr("game", 8 + 16 + 1, 90); take(12, 2); wear(12); G.log("talisman"); drop(7); settle()
pick(6); go(48, 14); give(6, 3); cast(0, 1); G.snap()
for _, c in ipairs({21, 22, 23}) do
    pick(c); go(48, 14)
    G.wr("game", PEOPLE_AT + 9, 30)
    command(9); G.choose(index(list(CARRIED), c)); G.wait(15); G.choose(0); G.wait(15); yes(); G.wait(110); settle()
    G.log("crystal, white-out " .. G.rd("more", 9)); G.snap()
end
assert(G.rd("more", 7) & 8 ~= 0, "Gimbal is not free")
cast(5, 16)
pick(16); drop(16); settle(); settle(); G.log("banshee " .. (G.rd("more", 7) & 1))
go(20, 14); G.wr("game", 8 + 32 + 1, 90); take(38, 4)
go(21, 28)
for i, who in ipairs({5, 4, 1, 6, 7, 2, 3, 0}) do
    for p = 0, 7 do if G.rd("game", PEOPLE_AT + 3 * p) ~= 100 then G.wr("game", PEOPLE_AT + 3 * p, 30) end; G.wr("game", 8 + 8 * p, 90, 90, 90); G.wr("game", 14 + 8 * p, 50) end   -- all awake and well
    command(11); G.choose(index(list(CARRIED), 38)); G.wait(15); G.choose(who); G.wait(15); yes(); G.wait(120)
    G.log("home " .. who .. ", " .. G.rd("more", 8)); if i == 1 then G.snap() end
    if i < 8 then settle() end
end
G.snap(); settle(); G.wait(40); G.snap(); settle(); G.wait(60)
G.log("the end, in play " .. G.rd("more", 1)); G.snap()
