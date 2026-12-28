-- Lists each burst of sound on the speaker: the changes, and the length in microseconds.
-- BURST is called with both. A test loads this file.
local machine = manager.machine
local io_space = machine.devices[":maincpu"].spaces["io"]
local n, first, last, level = 0, 0, 0, nil
local function flush() if n > 20 then BURST(n, math.floor((last - first) * 1000000 + .5)) end n = 0 end
SPEAKER = io_space:install_write_tap(0, 0xFFFF, "speaker", function(a, v)
    if a & 0xFF ~= 0xFE then return end
    local t = machine.time:as_double()
    if t - last > 0.012 then flush() end
    if v & 16 ~= level then level = v & 16; if n == 0 then first = t end; n = n + 1; last = t end
end)
