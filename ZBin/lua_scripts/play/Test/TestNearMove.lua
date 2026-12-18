
local wait_time = 20
local pos0 = CGeoPoint:new_local(-2500,0)

local get_pos = function()
    return CGeoPoint:new_local(player.posX("Defender")+30,0)
end

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
		if bufcnt(player.toTargetDist("Defender")<10,wait_time) then
            return "move"
		end
	end,
	Defender = task.goCmuRush(CGeoPoint:new_local(-2500,0),0, _, DSS_FLAG),
	match = "[D]"
},

["move"] = {
	switch = function()
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0,0),""..player.posX("Defender")+30,1)
	end,
	Defender = task.zget(),
	match = "[D]"
},

name = "TestNearMove",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}