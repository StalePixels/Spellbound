-- Writes the AY registers at each frame in which the tune has changed them. SPELL_AY is the file.
local cpu = manager.machine.devices[":maincpu"]
local io_space = cpu.spaces["io"]
local out = io.open(os.getenv("SPELL_AY"), "w")
local reg, r, frame, last = 0, {}, 0, ""
for i = 0, 15 do r[i] = 0 end
ay1 = io_space:install_write_tap(0, 0xFFFF, "ay", function(a, v)
    if a & 0xC002 == 0xC000 then if v < 16 then reg = v end
    elseif a & 0xC002 == 0x8000 then r[reg] = v end
end)
ay2 = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    local t = {}
    for i = 0, 10 do t[#t + 1] = string.format("%02x", (i == 6 or i == 7) and 0 or r[i]) end
    local s = table.concat(t)
    if s ~= last then out:write(frame, " ", s, "\n"); out:flush(); last = s end
end)
