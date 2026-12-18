local PASS_POS = {
	CGeoPoint:new_local(150, 1000),
	CGeoPoint:new_local(150, -1000),
	CGeoPoint:new_local(-400,757),
	CGeoPoint:new_local(-400,-757)

}

local index = math.random(4)
-- index = 3
index = 1

local RAND_PASS_POS = PASS_POS[index] 

local WAIT_POS = {
	CGeoPoint:new_local(-150, 1000),
	CGeoPoint:new_local(-150, -1000),
	CGeoPoint:new_local(-657,757),
	CGeoPoint:new_local(-657,-757)
}

local RAND_WAIT_POS = WAIT_POS[index]
local RAND_WAIT_POS2 = WAIT_POS[4-(index+1)%4]


local ourgoal = CGeoPoint:new_local(-param.pitchLength/2,0)

local RAND_PASS_POS_FUNC = function()
	return RAND_PASS_POS
end

local RAND_WAIT_POS_FUNC = function()
	return RAND_WAIT_POS
end

local RAND_WAIT_POS2_FUNC = function()
	return RAND_WAIT_POS2
end


function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel()
        end

        return messi:passVel()
    end
    return vel
end


local ZPASS = true

local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)

local FIX_BUF = 0

local noname = 0

local RECEIEVE_POS = function ()
	local chip_pos = ball.chipPredictPos()
	if chip_pos:x() > 9000 then
		return PASS_POS
	else
		return chip_pos
	end
end

gPlayTable.CreatePlay{
firstState = "initial",

["initial"] = {
	switch = function ()
		index = math.random(4)
		RAND_PASS_POS = PASS_POS[index] 
		RAND_WAIT_POS = WAIT_POS[index]
		RAND_WAIT_POS2 = WAIT_POS[4-(index+1)%4]
		return "start"
	end,
	Leader   = task.goSpeciPos(CGeoPoint:new_local(-200, -200), _, DSS_FLAG),
	Assister = task.goSpeciPos(RAND_WAIT_POS_FUNC, _, DSS_FLAG),
	Special  = task.goSpeciPos(RAND_WAIT_POS2_FUNC, _, DSS_FLAG ),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "(L)(A)(CF)(S)"
},

["start"] = {
	switch = function ()
		if cond.isNormalStart() then
			return "getdir"
		end
		if cond.ballMoved() then
			return "exit"
		end
	end,
	-- Leader   = task.goSpeciPos(CGeoPoint:new_local(-200, -200), _, DSS_FLAG),
	Leader   = task.staticGetBall(RAND_PASS_POS_FUNC, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Assister = task.goSpeciPos(RAND_WAIT_POS_FUNC, _, DSS_FLAG),
	Special  = task.goSpeciPos(RAND_WAIT_POS2_FUNC, _, DSS_FLAG ),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "(L)(A)(CF)(S)"
},


["getdir"] = {
	switch = function ()

		if bufcnt(player.toTargetDist("Leader") < 200 and player.toTargetDist("Assister"), 10,50)then
			return "pass"
		end
	end,
	-- Leader = task.staticGetBall(RAND_PASS_POS_FUNC,false),
	-- Leader = task.staticGetBall(RAND_PASS_POS_FUNC, _, _, flag.norush),
	Leader = task.staticGetBall(RAND_PASS_POS_FUNC, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),

	Assister = task.continue(),
	Special  = task.continue(),
	Center   = task.continue(),
	Fronter  = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{LACSF}"
},

["getball"] = {
	switch = function ()
		local to_goal_dir = (CGeoPoint:new_local(param.pitchLength / 2.0, 0) - player.pos("Leader")):dir()
		if player.infraredOn("Leader") then
			return "pass"
		end
		if cond.ballMoved() then
			return "exit"
		end
	end,
	-- Leader   = task.SlowGetBall(pos = RAND_PASS_POS_FUNC, dir = player.toPointDir(CGeoPoint:new_local(param.pitchLength / 2.0, 0),"Leader")),

	Leader = task.staticGetBall(RAND_PASS_POS_FUNC,false),
	-- Leader = task.zfreekick(RAND_PASS_POS_FUNC, _, _, flag.kick),

	Assister = task.continue(),
	Special  = task.continue(),
	Center   = task.continue(),
	Fronter  = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{LACSF}"
},

["pass"] = {
	switch = function ()
		-- if bufcnt(player.kickBall("Leader"), 1, 99999) then
		if player.kickBall("Leader") then
			noname, FIX_BUF = cp.toTargetTime(RAND_PASS_POS_FUNC)
			return "fix"
		end
	end,
	Leader   = task.zfreekick(RAND_PASS_POS_FUNC,_,_,flag.kick),
	-- Leader   = task.zget(RAND_PASS_POS_FUNC,_,_,flag.kick+flag.norush+flag.dribble),
	-- Leader = task.zfreekick(RAND_PASS_POS_FUNC, _, _, flag.kick+flag.norush),
	-- Leader = task.zget(RAND_PASS_POS_FUNC, _, _, flag.kick+flag.norush+flag.force_kick),
	-- Assister = task.goSpeciPos(CGeoPoint:new_local(-150, -2000), _, DSS_FLAG),
	Assister = task.continue(),
	Special  = task.continue(),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}[A][CF][S]"
},

["fix"] = {
	switch = function ()
		if bufcnt(true, FIX_BUF*0.5) then
			return "exit"
		end
	end,
	Leader   = task.stop(), 
	Assister = task.goSpeciPos(RAND_PASS_POS_FUNC, _, flag.not_avoid_our_vehicle),
	Special  = task.goSpeciPos(CGeoPoint:new_local(2500, -2000), _, DSS_FLAG),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}[A][CF][S]"
},

name = "Ref_KickOffV601",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
