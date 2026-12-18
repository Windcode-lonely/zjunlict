local center1 = CGeoPoint:new_local(2000,0)
local center2 = CGeoPoint:new_local(-1000,0)
local radius1 = 1000
local radius2 = 500
local time = 120
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
gPlayTable.CreatePlay{

firstState = "testState1",
["testState1"] = { 
	switch = function()
		if bufcnt(ball.valid(),15) then
			return "testState2"
		end
	end,
	match = ""
},
["test"] = { 
	switch = function()
	end,
	Kicker = task.goCircle(center1, radius1, 1),
	Tier = task.goCircle(center2, radius2, 0),
	match = ""
},
["init"] = { 
	switch = function()
		if bufcnt(player.toTargetDist("Kicker")<100, time) and player.toTargetDist("Tier")<100 then
			return "test"
		end
	end,
	Kicker = task.goCmuRush(center1 + CVector:new_local(radius1, 0), math.pi, _, DSS_FLAG),
	Tier = task.goCmuRush(center2 + CVector:new_local(radius2, 0), math.pi, _, DSS_FLAG),
	match = ""
},
["testState2"] = { 
	switch = function()
		local dist = ball.velMod()*ball.velMod()/700--152simulation
		debugEngine:gui_debug_x(ball.pos() + Utils.Polar2Vector(dist, ball.velDir()))
		--print(ball.pos() + Utils.Polar2Vector(dist, ball.velDir())
		if bufcnt(not ball.valid(),10) then
			return "testState1"
		end
		-- if bufcnt(player.kickBall("Goalie"), 1,400) then
		-- 	return "testState3"
		-- end
	end,
	match = ""
},

name = "TestForFriction",
applicable ={
        exp = "a",
        a = true
},
attribute = "attack",
timeout   = 99999
}
