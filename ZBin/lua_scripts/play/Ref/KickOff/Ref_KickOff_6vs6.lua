local Init_Pos = {
	CGeoPoint:new_local(-3000,2000),
	CGeoPoint:new_local(-3000,-2000),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 500, 200),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 500, -200),
}

local Pass_Pos = {
	CGeoPoint:new_local(3500,-2000),
	CGeoPoint:new_local(3500,2000),
}

local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)

local randFlag = 0
local fixTime = 0

local PASS_POS = function()
    return Pass_Pos[randFlag]
end

local KICKOFF_POS = function()
    return Init_Pos[randFlag]
end

local ASSISTER_TASK = function()
	return randFlag == 1 and task.zget(PASS_POS,_,cp.toTarget(PASS_POS),flag.kick+flag.chip) or task.zdrag(pos.getOtherPos(1))
end

local SPECIAL_TASK = function()
	return randFlag == 2 and task.zget(PASS_POS,_,cp.toTarget(PASS_POS),flag.kick+flag.chip) or task.zdrag(pos.getOtherPos(1))
end

gPlayTable.CreatePlay{

firstState = "initial",

["initial"] = {
	switch = function ()
		if vision:getValidNum() <= 2 then
			return "Direct"
		end
        math.randomseed(os.time())
        randFlag = math.random(2)
		return "Start"
	end,
	Leader   = task.goSpeciPos(CGeoPoint:new_local(-200, -200), _, DSS_FLAG),
	Assister = task.goCmuRush(Init_Pos[1],_,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],_,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

["Direct"] = {
	switch = function ()
		if cond.isNormalStart() then
			return "DirectKick"
		end
	end,
	Leader   = task.staticGetBall(CGeoPoint:new_local(param.pitchLength / 2, 0), _, DSS_FLAG),
	Assister = task.goCmuRush(Init_Pos[1],_,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],_,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

["DirectKick"] = {
	switch = function ()
		if player.kickBall("Leader") then
			return "exit"
		end
		if cond.ballMoved() then
			return "exit"
		end
	end,
	Leader   = task.zfreekick(CGeoPoint:new_local(param.pitchLength / 2, 0), 4000,_,flag.kick + flag.chip),
	Assister = task.goCmuRush(Init_Pos[1],_,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],_,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

["Start"] = {
	switch = function ()
		if cond.isNormalStart() then
			return "Getdir"
		end
		if cond.ballMoved() then
			return "exit"
		end
	end,
	Leader   = task.staticGetBall(KICKOFF_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = task.goCmuRush(Init_Pos[1],_,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],_,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

["Getdir"] = {
	switch = function ()
		if bufcnt(player.toTargetDist("Leader") < 200, 10, 200) then
			return "Pass"
		end
		if cond.ballMoved() then
			return "exit"
		end
	end,
	Leader   = task.staticGetBall(KICKOFF_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = task.continue(),
	Special  = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

["Pass"] = {
	switch = function ()
		if player.kickBall("Leader") then
			return "SecondPass"
		end
		if cond.ballMoved() then
			return "exit"
		end
	end,
	Leader   = task.zfreekick(KICKOFF_POS,3000,_,flag.kick),  -- Leader   = task.zfreekick(KICKOFF_POS,_,_,flag.kick), power too large
	Assister = task.continue(),
	Special  = task.continue(),
	Middle   = task.zback(2,2),
	Defender = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

["SecondPass"] = {
	switch = function ()
		if player.kickBall("Assister") or player.kickBall("Special") then
			fixTime = cp.toTargetTime(PASS_POS) * 0.5
			return "Fix"
		end
		if bufcnt(true, 350) then
			return "exit"
		end
	end,
	Leader   = task.zdrag(PASS_POS),
	Assister = ASSISTER_TASK,
	Special  = SPECIAL_TASK,
	Middle   = task.zback(2,2),
	Defender = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

["Fix"] = {
	switch = function ()
		if bufcnt(true, fixTime) then
			return "exit"
		end
	end,
	Leader   = task.goCmuRush(PASS_POS,player.toBallDir,_,DSS_FLAG),
	Assister = task.zdrag(pos.getOtherPos(2)),
	Special  = task.zdrag(pos.getOtherPos(1)),
	Middle   = task.zback(2,2),
	Defender = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "{L}{ASMD}"
},

name = "Ref_KickOff_6vs6",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}