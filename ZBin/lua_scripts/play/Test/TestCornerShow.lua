local testPos = {
	CGeoPoint:new_local(6000,0)
}

local getTarget = function()
	return function()
		return player.pos("Leader")
	end
end

local getFlag = function()
	return function()
		if messi:needKick() == true then
			return flag.kick
		else
			return flag.safe + flag.dribble + flag.rush
		end
	end
end

local getWaitPos = function()
	return CGeoPoint:new_local(4000,2500)
end

local getShootPos = function()
	return function()
		-- return CGeoPoint:new_local(paramAdj:getParam(0),paramAdj:getParam(1))
		return CGeoPoint:new_local(2600,-800)
	end
end

local getWaitDir = function()
	return function()
		return player.toBallDir("Leader")
	end
end

gPlayTable.CreatePlay{

firstState = "initState",

["initState"] = {
	switch = function()
		if IS_YELLOW then
			return "defend"
		else
			return "fetch"
		end
	end,

	match = ""
},

["fetch"] = {
	switch = function()
		-- if IS_YELLOW then
		-- 	return "defend"
		-- end
		if bufcnt(player.toPointDist("Assister",getWaitPos()) < 200, 40) then
			return "pass"
		end
	end,
	["Assister"] = task.fetchBall(getWaitPos(),_,true),
	["Leader"] = task.goCmuRush(getShootPos(),getWaitDir()),
	match = "[LA]"
},

["pass"] = {
	switch = function()
		if player.kickBall("Assister") then
			-- paramAdj:execute()
			return "shoot"
		end
		-- if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
		-- 	debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
		-- 	return "fetch"		
		-- end
	end,
-- zget(target, waitpos, p, f,freekickflag, precision)
	["Assister"] = task.zget(getTarget(),_,_,getFlag(),_,1),
	["Leader"] = task.goCmuRush(getShootPos(),getWaitDir()),
	match = "{LA}"
},

["shoot"] = {
	switch = function()
		-- if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
		-- 	debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
		-- 	return "fetch"
		-- end
		if player.kickBall("Leader") or bufcnt(true,500) then
			return "wait"
		end
	end,
	["Assister"] = task.stop(),
	["Leader"] = task.zget(testPos[1],_,_,flag.kick,_,1),
	match = "{LA}"
},

["wait"] = {
	switch = function()
		if bufcnt(not ball.inTheirPenaltyCheck(0),60,300) or ball.posX() > param.pitchLength / 2 then
			-- paramAdj:reset()
			return "fetch"
		end
	end,
	["Assister"] = task.stop(),
	["Leader"] = task.stop(),
	match = "{LA}"
},

["defend"] = {
	switch = function()
		if player.infraredCount("Goalie") > 30 or bufcnt(ball.inOurPenaltyCheck(200),50) then
			return "reset"
		end
	end,
	Leader   = task.zback(2,1),
	Receiver = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[LR]"
},

["stop"] = {
	switch = function()
		if player.infraredCount("Goalie") > 30 or bufcnt(ball.inOurPenaltyCheck(0),50) then
			return "reset"
		end
	end,
	Leader   = task.stop(),
	Receiver = task.stop(),
	Goalie   = task.zgoalie(),
	match    = "[LR]"
},

["reset"] = {
	switch = function()
		if ball.toPointDist(CGeoPoint:new_local(-4000, -2500)) < 300 then
			return "defend"
		end
	end,
	Leader   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2+100, -param.penaltyWidth/2-200),_,_,flag.avoid_stop_ball_circle+flag.free_kick),
	Receiver = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2+300, -param.penaltyWidth/2-200),_,_,flag.avoid_stop_ball_circle+flag.free_kick),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0),_,_,flag.avoid_stop_ball_circle+flag.free_kick),
	match    = "[LR]"
},

name = "TestCornerShow",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}