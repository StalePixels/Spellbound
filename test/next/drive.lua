-- Plays the game on the Next from a script. SPELL_DO is a file of Lua that gets a table G:
-- G.wait(frames), G.press(key, frames), G.choose(line), G.fire(), G.play() from the title into a game,
-- G.rd(name, offset), G.wr(name, offset, value), G.snap(), G.log(text), G.done().
-- SPELL_MAP is the link map of the NEX. The names are those of the C program: game, more, settings.
local G, map = {}, {}
for l in io.lines(os.getenv("SPELL_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+)")
    if n then map[n] = tonumber(a, 16) end
end
local machine = manager.machine
local mem = machine.devices[":maincpu"].spaces["program"]
G.map, G.mem, G.frame = map, mem, 0
local held = {}
local function field(name)
    for _, port in pairs(machine.ioport.ports) do
        for n, f in pairs(port.fields) do
            if n == name or #name == 1 and n:sub(1, 2) == name:lower() .. " " then return f end
        end
    end
    error("no key " .. name)
end
function G.wait(n) for _ = 1, n do coroutine.yield() end end
function G.press(name, n)
    local f = field(name)
    f:set_value(1); G.wait(n or 5); f:clear_value(); G.wait(5)
end
function G.hold(name, on) if on then field(name):set_value(1) else field(name):clear_value() end end
function G.fire() G.press("SPACE", 5); G.wait(20) end
function G.choose(line)
    if line > 0 then G.press("Z", math.floor(4 * line * (G.scale or 1) + .5)) end      -- 2 pixels for each frame
    G.fire(); G.wait(20)
end
function G.rd(name, at) return mem:read_u8(map[name] + at) end
function G.wr(name, at, ...) for i, v in ipairs({...}) do mem:write_u8(map[name] + at + i - 1, v) end end
function G.snap() machine.video:snapshot() end
function G.log(s) print("harness: say " .. s) end
function G.play()
    while G.rd("more", 1) ~= 1 do
        G.wait(50)
        if G.frame > 1100 then G.choose(6); G.wait(50) end
    end
    while G.rd("solid", 767) == 0 do G.wait(5) end
    G.wait(110)
end
function G.done() machine:exit() end
local script = assert(loadfile(os.getenv("SPELL_DO")))
local co = coroutine.create(function() script(G); G.done() end)
DRIVE = emu.add_machine_frame_notifier(function()
    G.frame = G.frame + 1
    if coroutine.status(co) == "dead" then return end
    local ok, why = coroutine.resume(co)
    if not ok then G.log("error: " .. tostring(why)); G.done() end
end)
