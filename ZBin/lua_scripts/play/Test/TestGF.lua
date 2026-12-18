local testPos  = {
	CGeoPoint:new_local(-2000,0),
	CGeoPoint:new_local(2000,-1000),
	CGeoPoint:new_local(-2000,-1000),
    CGeoPoint:new_local(2000, 1000),
	CGeoPoint:new_local(-2000,0),
	CGeoPoint:new_local(500,0)
}

local testVel = {
	CVector:new_local(-1000, 0),
	CVector:new_local(1000, 0)
}

local vel = CVector:new_local(0, 0)
local maxvel=0
local time = 120
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
-- local DSS_FLAG = 0

gPlayTable.CreatePlay{

firstState = "ready",
["ready"] = {
	switch = function()
		if cond.ballPlaceFinish() then
			return "Kick"
		end
	end,
	Kicker = task.goCmuRush(testPos[1], 0, _, DSS_FLAG, _, testVel[1]),
	Tier = task.fetchBall(testPos[3], 0, true),
    -- Leader = task.zback(2,1),
	-- Assister = task.zback(2,2),
	-- -- Special = task.zback(3, 3),
	-- Goalie = task.zgoalie(),
	-- Breaker = task.zmarking("Zero"),
	-- Kicker = task.zmarking("Zero"),
	-- Kicker = task.zget(testPos[2],_,_,flag.kick),
	-- Tier = task.goCmuRush(testPos[2],0, _, DSS_FLAG),
	-- Kicker = task.goCmuRush(testPos[1],0, _, DSS_FLAG),
	match = ""
},

["Kick"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Tier"), 5) then
			return "Reach"
		end
	end,
	Kicker = task.goCmuRush(testPos[1], 0, _, DSS_FLAG, _, testVel[1]),
	Tier = task.zget(CGeoPoint:new_local(1000, 1000), _, 3000, flag.kick),
    -- Leader = task.zback(2,1),
	-- Assister = task.zback(2,2),
	-- -- Special = task.zback(3, 3),
	-- Goalie = task.zgoalie(),
	-- Breaker = task.zmarking("Zero"),
	-- Kicker = task.zmarking("Zero"),
	-- Kicker = task.zget(testPos[2],_,_,flag.kick),
	-- Tier = task.goCmuRush(testPos[2],0, _, DSS_FLAG),
	-- Kicker = task.goCmuRush(testPos[1],0, _, DSS_FLAG),
	match = ""
},

["Reach"]= {
	switch = function()
		if bufcnt(player.infraredOn("Kicker"), 100) then
			return "ready"
		end
	end,
	Kicker = task.zget("Tier"),
	Tier = task.goCmuRush(testPos[3]),
    -- Leader = task.zback(2,1),
	-- Assister = task.zback(2,2),
	match = ""
},

["run1"] = {
  switch = function()
	if bufcnt(player.infraredOn("Kicker"),10) and ball.inOurPenaltyCheck(100)==false and ball.inTheirPenaltyCheck(100)==false then
      return "run2"
    end
  end,
  Kicker = task.fetchBall(testPos[1],0,0), 
  -- Kicker = task.goCmuRush(ball.pos(),math.pi/4, _, DSS_FLAG),
  match = ""
},

["run2"] = {
	switch = function()
		if ball.inOurPenaltyCheck(100) or ball.inTheirPenaltyCheck(100) then
			return "run1"
		end
		if player.toTargetDist("Kicker")<500 then
			return "run3"
		end
	end,
	Kicker = task.goSelfPass(testPos[1], math.atan2(testPos[2]:y()-testPos[1]:y(), testPos[2]:x()-testPos[1]:x()), 0),
	-- Kicker = task.goSelfPass(testPos[1], math.atan2(testPos[2]:y()-testPos[1]:y(), testPos[2]:x()-testPos[1]:x()), 0),
	match = ""
},

["run3"] = {
	switch = function()
		if ball.inOurPenaltyCheck(100) or ball.inTheirPenaltyCheck(100) then
			return "run1"
		end
		if player.toTargetDist("Kicker")<500 then
			return "run2"
		end
	end,
	Kicker = task.goSelfPass(testPos[2], math.atan2(testPos[1]:y()-testPos[2]:y(), testPos[1]:x()-testPos[2]:x()), 0),

	match = ""
},

["run4"] = {
	switch = function()
		if player.toTargetDist("Kicker")<500 then
			return "run2"
		end
	end,
	Kicker = task.goSelfPass(testPos[3], math.atan2(testPos[1]:y()-testPos[3]:y(), testPos[1]:x()-testPos[3]:x()), 0),
	match = ""
},

["testfreekick"] = {
	switch = function()
	end,
	Kicker = task.zfreekick(testPos[1], _, _, flag.kick),
	match = ""
},

["testcirclemotion"] = {
	switch = function()
	end,
	Kicker = task.goCircleV2(testPos[3], math.pi, _, 0, 1),
	match = ""
},

["testZMarking"] = {
	switch = function()
	end,
	Kicker = task.zmarking("Zero",_,getAttackerNum(0)),
	match = ""
},

["SPasstestZMarking"] = {
	switch = function()
	end,
	Leader = task.zget(),
	Assister = task.zmarking("Zero",_,getAttackerNum(0)),
	Center = task.zback(1,1),
	match = "{LAC}"
},

["testDribble"] = {
	switch = function()
	end,
	Kicker = task.zget(),

	match = ""
},

["testGo1"] = {
	switch = function()
		if bufcnt(player.toTargetDist("Kicker")<10, 10) then
			return "testGo2"
		end
	end,
	Kicker = task.goCmuRush(testPos[1],math.pi/2, _, DSS_FLAG),
	match = ""
},

["testGo2"] = {
	switch = function()
		if bufcnt(player.toTargetDist("Kicker")<10, 10) then
			return "testGo1"
		end
	end,
	Kicker = task.goCmuRush(testPos[2], -math.pi/2, _, DSS_FLAG),
	match = ""
},

name = "TestGF",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}