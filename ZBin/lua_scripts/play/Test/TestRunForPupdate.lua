local testPos  = {
	CGeoPoint:new_local(0,2000),
	CGeoPoint:new_local(2000,-500),
	CGeoPoint:new_local(-2000,-500),
	CGeoPoint:new_local(-2000,0),
	CGeoPoint:new_local(500,0)
}

local vel = CVector:new_local(0, 0)
local maxvel=0
local time = 120
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
gPlayTable.CreatePlay{

firstState = "test",
["test"] = {
	switch = function()

	end,

	Goalie = task.zgoalie(),


	match = ""
},

["run1"] = {
  switch = function()
	if bufcnt(player.infraredOn("Kicker"),10) then
      return "run2"
    end
  end,
  Kicker = task.fetchBall(testPos[1],0,0), 
  -- Kicker = task.goCmuRush(ball.pos(),math.pi/4, _, DSS_FLAG),
  match = ""
},

["run2"] = {
	switch = function()
		-- if player.posY("Kicker")>2000 then
		-- 	return "run3"
		-- end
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
		if player.toTargetDist("Kicker")<500 then
			return "run4"
		end
	end,
	Kicker = task.goSelfPass(testPos[2], math.atan2(testPos[3]:y()-testPos[2]:y(), testPos[3]:x()-testPos[2]:x()), 0),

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

name = "TestRunForPupdate",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}

