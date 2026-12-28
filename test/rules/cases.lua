-- Runs the cases of rules.py in the original: SPELL_CASES is their file. See host.c for the form.
local K = ...
local cases, case = {}, nil
for line in io.lines(os.getenv("SPELL_CASES")) do
    local seed, kind, arg = line:match("^case (%d+) (%a+) ?(%S*)")
    local a, v = line:match("^(%x+) (%x+)$")
    if seed then case = {seed = tonumber(seed), kind = kind, arg = arg, set = {}}; cases[#cases + 1] = case
    elseif a then case.set[#case.set + 1] = {tonumber(a, 16), tonumber(v, 16)} end
end
local kind = cases[1].kind
local n, seed, why, steps, base = 0, 0, 1, 0, {}
local one = {0x5C95, 0x6465, 0x6484, 0x6490, 0x648A, 0x649B, 0x649C, 0x649D, 0x5C76, 0x5C77, 0x9A50, 0x649E, 0x6499, 0x64A1}
local walls = {0xD297, 0xDABF, 0xD2A7, 0xDACF}
local function each(f)
    for a = 0x62C2, 0x63F1 do f(a) end
    for a = 0x64C1, 0x64F9 do f(a) end
    for a = 0x982A, 0x989B do f(a) end
    for _, a in ipairs(one) do f(a) end
end
local function bank3(f)
    K.io:write_u8(0x7FFD, 0x13); f(); K.io:write_u8(0x7FFD, 0x10)
end
local function finish()
    if n == 0 then return end
    local t = {}
    each(function(a) t[#t + 1] = string.format("%02x", (a == 0x630C or a == 0x630D) and 0 or K.read(a)) end)
    t[#t + 1] = string.format("%02x%02x", K.read(0x648B) & 7, K.read(0x648C) & 3)
    bank3(function() t[#t + 1] = string.format("%02x%02x%02x", K.read(0xE420), K.read(0xD297), K.read(0xDABF)) end)
    for i = 0, 3 do for b = 0, 3 do t[#t + 1] = string.format("%02x", K.read(0x8EE6 + 8 * i + b)) end end
    K.log("stop " .. why); K.log("state " .. table.concat(t))
end
local function begin()
    n = n + 1
    case = cases[n]
    if not case then K.done() return end
    seed, why, steps = case.seed, 1, 0
    K.cpu.state["IY"].value = 0x5C3A         -- the exit of a death in the clock takes it from the stack
    each(function(a) K.write(a, base[a]) end)
    for i, v in ipairs({{12, 0x70, 4, 2}, {12, 0x70, 2, 0xFC}, {200, 0x78, 0xFC, 2}, {200, 0x78, 0xFE, 0xFC}}) do
        for b = 1, 4 do K.write(0x8EE6 + 8 * i - 8 + b - 1, v[b]) end
    end
    bank3(function() K.write(0xE420, 0x7F); K.write(0xE3A0, 0x45); for _, a in ipairs(walls) do K.write(a, 0x13) end end)
    K.write(0x9A93, 0x45); K.write(0x9BAB, 0x45)
    K.write(0x648B, 0); K.write(0x648C, 0); K.write(0x64AC, 0); K.write(0x64B2, 0)
    K.write(0x6486, 0x29); K.write(0x6487, 0x85); K.write(0x5C78, 0); K.write(0x5C79, 0)
    K.write(0x630E, 0); K.write(0x630F, 0)
    for _, s in ipairs(case.set) do
        if s[1] == 0xE420 then bank3(function() K.write(s[1], s[2]) end) else K.write(s[1], s[2]) end
        if s[1] == 0x6490 then K.write(0x6486, 0x29 + s[2]) end
    end
    K.log("case")
end
local function at(a, f)     -- f gives a byte to run in place of the instruction, or nothing
    K.taps[#K.taps + 1] = K.mem:install_read_tap(a, a, "c" .. a, function(_, data)
        if K.pc() == a then return f(K.cpu, data) or data end
    end)
end
local function hl(c) return c.state["HL"].value end
local function a_f(c, a) c.state["AF"].value = a << 8 | (a == 0 and 0x40 or 0) end
-- Sounds, colours that run and copies of the screen take time and change nothing.
local still = {0x9377, 0x9398, 0x93A0, 0x93A8, 0x93DB, 0x87ED, 0xB2D1, 0x6AA8, 0x9594, 0x9246, 0x7312, 0x685D}
local function jump(a, to) K.write(a, 0xC3); K.write(a + 1, to & 255); K.write(a + 2, to >> 8) end
local begun = false
K.start(function()
    if begun then return end
    begun = true
    each(function(a) base[a] = K.read(a) end)
    for _, a in ipairs(still) do K.write(a, 0xC9) end
    K.write(0x8EC5, 0xC9)
    K.write(0xA7CD, 0)                              -- the count of interrupts stands
    if kind ~= "tick" then K.write(0xA7FA, 0xC9) end
    jump(0xB321, 0x6D27)
    at(0xB321, function() why = 2 end)
    at(0xAFF9, function() K.log("wait"); K.write(0x64A8, 6); return 0xC9 end)
    if kind ~= "walk" then
        at(0x8F9D, function(c)
            local a = hl(c)
            K.log(string.format("text %d %04x", a < 0xC000 and 0 or K.read(0x64A8), a))
        end)
        local function window(c)
            local w = c.state["AF"].value >> 8
            K.log(string.format("window %d %d %d", w, K.read(0x98AF + 8 * w), K.read(0x98B0 + 8 * w)))
        end
        at(0x90AF, window); at(0x90B7, window)
        at(0x8F5C, function(c) K.log(string.format("number %d %04x %d", K.read(0x64A8), hl(c), c.state["AF"].value >> 8)) end)
        at(0x91EC, function(c)
            if K.read(0x9118) ~= 0x69 then return end
            local lines = K.read(0x6475) - K.read(0x6473) - K.read(0x649A)
            seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
            local p = (seed >> 16) % lines
            if lines == 2 then p = (seed >> 16) % 12 == 0 and 1 or 0 end    -- most questions get a yes
            -- "5,_,3": answers of the case, _ is one by chance
            local want, rest = case.arg:match("^([^,]+),?(.*)")
            if want then case.arg = rest; if want ~= "_" then p = tonumber(want) % lines end end
            K.log(string.format("pick %d of %d", p, lines))
            a_f(c, p)
            return 0xC9
        end)
    end
    if kind == "command" then
        jump(0x6D2A, 0x7B78)
        at(0x7B78, function(c)

            finish(); begin()
            c.state["SP"].value = 0x6680
        end)
    elseif kind == "tick" then
        -- A loop in the printer buffer that counts and runs the clock.
        local code = {0xF3, 0x31, 0x50, 0x66, 0xED, 0x4B, 0xFE, 0x5B, 0xC5, 0x2A, 0x78, 0x5C, 0x23, 0x22, 0x78, 0x5C,
            0xCD, 0xFA, 0xA7, 0xC1, 0x0B, 0x78, 0xB1, 0x20, 0xEF, 0x18, 0xE5}
        for i, v in ipairs(code) do K.write(0x5B00 + i - 1, v) end
        jump(0x6D2A, 0x5B00); jump(0xB321, 0x5B00)
        at(0xB2F3, function() K.write(0xA7FA, 0xC9) end)    -- the end of a game stops the clock
        at(0x5B00, function()
            finish(); begin(); K.write(0xA7FA, 0x3A)
            if case then K.write(0x5BFE, tonumber(case.arg) & 255); K.write(0x5BFF, tonumber(case.arg) >> 8) end
        end)
    else
        local bits = {L = 1, R = 2, U = 4, l = 5, r = 6}
        local fresh = true
        at(0x6D27, function(c)
            if fresh then fresh = false; begin(); c.state["SP"].value = 0x6680 end
        end)
        at(0xB321, function() finish(); fresh = true end)
        at(0xA5C9, function(c)
            local x, y = (K.read(0x630A) + K.read(0x630E)) & 255, (K.read(0x630B) + K.read(0x630F)) & 255
            K.log(string.format("at %d %d %d", K.read(0x5C95), x, y))
            steps = steps + 1
            if steps == 400 then
                K.write(0x630A, x); K.write(0x630B, y)
                why = 9
                finish()
                fresh = true
                c.state["SP"].value = 0x667E
                K.write(0x667E, 0x27); K.write(0x667F, 0x6D)
                return 0xC9
            end
        end)
        at(0xAF35, function(c)
            local i = (steps // 8) % #case.arg + 1
            a_f(c, bits[case.arg:sub(i, i)] or 0)
            return 0xC9
        end)
        jump(0x6D2A, 0x6D27)
        at(0x6D2A, function() K.write(0x6D2A, 0xCD); K.write(0x6D2B, 0x49); K.write(0x6D2C, 0x73); return 0xCD end)
    end
end)
