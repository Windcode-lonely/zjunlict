local Init_Pos = {
	CGeoPoint:new_local(-3000,2000),
	CGeoPoint:new_local(-3000,-2000),
	CGeoPoint:new_local(-2500,3500),
	CGeoPoint:new_local(-2500,-3500),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 500, 200),
	CGeoPoint:new_local(- param.pitchLength / 2 + param.penaltyDepth + 500, -200),
}

local Pass_Pos = {
	CGeoPoint:new_local(3000,-2000),
	CGeoPoint:new_local(3000,2000),
}

local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle

function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel()
        end

        return messi:passVel()
    end
    return vel
end

gPlayTable.CreatePlay{
firstState = "initial",

["initial"] = {
	switch = function ()
		return "Start"
	end,
	Leader   = task.goSpeciPos(CGeoPoint:new_local(-200, -200), _, DSS_FLAG),
	Assister = task.goCmuRush(Init_Pos[1],player.toBallDir,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],player.toBallDir,_,DSS_FLAG),
	Center   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[5],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[6],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMD}"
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
	Leader   = task.staticGetBall(Init_Pos[1], false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = task.goCmuRush(Init_Pos[1],player.toBallDir,_,DSS_FLAG),
	Special  = task.goCmuRush(Init_Pos[2],player.toBallDir,_,DSS_FLAG),
	Center   = task.goCmuRush(Init_Pos[3],player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(Init_Pos[4],player.toBallDir,_,DSS_FLAG),
	Middle   = task.goCmuRush(Init_Pos[5],player.toBallDir,_,DSS_FLAG),
	Defender = task.goCmuRush(Init_Pos[6],player.toBallDir,_,DSS_FLAG),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMD}"
},

["Getdir"] = {
	switch = function ()
		if bufcnt(player.toTargetDist("Leader") < 200 and player.toTargetDist("Assister") < 200, 10, 200) then
			return "Pass"
		end
	end,
	Leader   = task.staticGetBall(Init_Pos[1], false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = task.continue(),
	Special  = task.continue(),
	Center   = task.continue(),
	Fronter  = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{LACSFMD}"
},

["Pass"] = {
	switch = function ()
		if player.kickBall("Leader") then
			return "SecondPass"
		end
	end,
	Leader   = task.zfreekick(Init_Pos[1],3500,_,flag.kick),
	Assister = task.continue(),
	Special  = task.continue(),
	Center   = task.continue(),
	Fronter  = task.continue(),
	Middle   = task.zback(2,2),
	Defender = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMD}"
},

["SecondPass"] = {
	switch = function ()
		if player.kickBall("Assister") then
			return "exit"
		end
	end,
	Leader   = task.zdrag(Pass_Pos[1]),
	Assister = task.zget(Pass_Pos[1],_,4300,flag.kick+flag.chip),
	Special  = task.zdrag(pos.getOtherPos(3)),
	Center   = task.zdrag(pos.getOtherPos(2)),
	Fronter  = task.zdrag(pos.getOtherPos(1)),
	Middle   = task.zback(2,2),
	Defender = task.zback(2,1),
	Goalie   = task.zgoalie(),
	match    = "{LASCFMD}"
},

name = "Ref_KickOff_8vs8",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
