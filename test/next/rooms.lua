-- Takes the knight into each room and writes `solid` of it to SPELL_OUT. rooms.py compares it with
-- the original. The numbers 7, 72, 73 and 79 are places in more_t and game_t.
local map={}
for l in io.lines(os.getenv("SPELL_MAP")) do local n,a=l:match("^_([%w_]+)%s+= %$(%x+)"); if n then map[n]=tonumber(a,16) end end
local mem=manager.machine.devices[":maincpu"].spaces["program"]
local start=0
local function key(name,on)
  for _,p in pairs(manager.machine.ioport.ports) do for n,k in pairs(p.fields) do
    if n:sub(1,#name)==name then if on then k:set_value(1) else k:clear_value() end end
  end end
end
local out=io.open(os.getenv("SPELL_OUT"),"wb"); local f,n,wait=0,-1,0
sb=emu.add_machine_frame_notifier(function()
  f=f+1
  if mem:read_u8(map.more+1)~=1 then
    if f>1100 then local k=(f-1100)%300; key("z    Z",k<24); key("SPACE",k>60 and k<66) end
    start=f
    return
  end
  key("SPACE",false)
  if f<start+200 then return end
  if n>=57 then return end
  if n>=0 then mem:write_u8(map.game+73,96) end
  if wait>0 then wait=wait-1; return end
  if n>=0 then
    local t={} for i=0,767 do t[#t+1]=string.char(mem:read_u8(map.solid+i)) end
    out:write(table.concat(t)); out:flush()
  end
  n=n+1
  if n==57 then out:close(); print("harness: rooms done f"..f); return end
  -- walk out of the room: the exits all lead to room n
  for i=0,113 do mem:write_u8(map.more+79+i,n) end
  mem:write_u8(map.game+0,100); mem:write_u8(map.more+7,0x1C)
  mem:write_u8(map.game+72,1); mem:write_u8(map.game+73,96)
  wait=22
end)
