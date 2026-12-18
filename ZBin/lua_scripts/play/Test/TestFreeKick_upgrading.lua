local sPos = ball.antiYPos(CGeoPoint:new_local(3200,1300))
local pPos = pos.passForTouch(sPos)
local fPos = {
	ball.antiYPos(CGeoPoint:new_local(3000,0)),
	-- ball.antiYPos(CGeoPoint:new_local(-500,2400)) -- [1]
	ball.antiYPos(CGeoPoint:new_local(1200,-2900)) -- [2]

}

local pass_pos = messi:freeKickPos();

local PASS_POS = function ()
	return pass_pos
end
local Goalpos = CGeoPoint(param.pitchLength/2,0)

local StartPos = function()
	local x = math.random(param.pitchLength/2.0-1000,param.pitchLength/2.0-100)
	local y = math.random()
	if y > 0.5 then
		y = math.random(param.pitchWidth / 2.0-1000,param.pitchWidth / 2.0-250)
	else
		y = -math.random(param.pitchWidth / 2.0-1000,param.pitchWidth / 2.0-250)
	end
	return CGeoPoint:new_local(x, y)
end

local ZJUPOS = StartPos()
local function fetchPos()
	return ZJUPOS
end

gPlayTable.CreatePlay{

firstState = "reset",
["goto"] = {
	switch = function()
		if bufcnt(player.toTargetDist("Receiver")<200,20) then
			return "wait"
		end
	end,
	Leader = task.staticGetBall(PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
	match  = "{LR}"
},
["wait"] = {  
	switch = function()
		if bufcnt(player.toTargetDist("Receiver")<200,20) then
			return "pass"
		end
	end,
	Leader = task.slowGetBall(PASS_POS,false),
	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
	match = "{LR}"
},
["pass"] = {
	switch = function()
		if player.kickBall("Leader") then
			return "kick"
		end
	end,
	Leader = task.zget(PASS_POS,nil,nil, flag.kick  + flag.dribble + flag.safe),
	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
	match = "{LR}"
},

["kick"] = {
	switch = function()
		if player.kickBall("Receiver") then
			ZJUPOS = StartPos()
			return "reset"
		end
	end,
	Receiver = task.zget(_, Goalpos, _, flag.kick,_,0.8),
	Leader = task.stop(),
	match  = "{LR}"
},

["reset"] = {
	switch = function()
		if bufcnt(player.toPointDist("Leader", ZJUPOS) < 200, 20) then
			pass_pos = messi:freeKickPos()
			return "goto"
		end
	end,
	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
	Leader = task.fetchBall(fetchPos, _, true),
	match  = "{LR}"
},

name = "TestFreeKick_upgrading",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
