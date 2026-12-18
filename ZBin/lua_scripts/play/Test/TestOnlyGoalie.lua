local testPos  = {
	CGeoPoint:new_local(0,0),
	CGeoPoint:new_local(1000,-300),
	CGeoPoint:new_local(-2000,2300),
	CGeoPoint:new_local(-1000,-1000)
}




local DefendPos = function()


	-- return function()
		local x = math.random(param.pitchLength/2 - param.penaltyDepth*1.2, param.pitchLength/2)
	
		local y = math.random(-param.pitchWidth/2*1.2,param.pitchWidth/2*1.2)
		if math.abs(y)>=param.pitchWidth/2 then
			x = -math.random(param.pitchLength/2 - param.penaltyDepth*1.2, param.pitchLength/2)
		else
			x = -math.random(param.pitchLength/2 - param.penaltyDepth*1.2,param.pitchLength/2 - param.penaltyDepth)
		end
		return CGeoPoint:new_local(x,y)
	-- end
end

local NewDefendPos = DefendPos()



local vel = CVector:new_local(0, 0)
local maxvel=0
local time = 120
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
gPlayTable.CreatePlay{

firstState = "Defend",
["Defend"] = {
	switch = function()
		if bufcnt(enemy.nearestToBalldist()>1000,10) then
			if ball.posX()>param.pitchLength/2 or ball.velX()<-100 then
				NewDefendPos = DefendPos()
				NewDefendPos2 = DefendPos()
				NewDefendPos3 = DefendPos()
				NewDefendPos4 = DefendPos()
				NewDefendPos5 = DefendPos()


				return "GoNewPos"
			end
		end
	end,
	Leader = task.stop(),
	Assister = task.stop(),
	Special = task.stop(),
	Center = task.stop(),
	Breaker = task.stop(),

	Goalie = task.zgoalie(),
	
	-- Kicker = task.zmarking("Zero"),
	-- Kicker = task.zget(testPos[2],_,_,flag.kick),
	-- Tier = task.goCmuRush(testPos[2],0, _, DSS_FLAG),
	-- Kicker = task.goCmuRush(testPos[1],0, _, DSS_FLAG),
	match = "[LASCB]"
},

["GoNewPos"] = {
	switch = function()

		if bufcnt(player.toTargetDist('Leader')<200,200) then
			return "Defend"
		end
	end,

	Leader = task.goCmuRush(NewDefendPos),
	Assister = task.goCmuRush(NewDefendPos2),
	Special = task.goCmuRush(NewDefendPos3),
	Center = task.goCmuRush(NewDefendPos4),
	Breaker = task.goCmuRush(NewDefendPos5),

	Goalie = task.zgoalie(),
	-- Kicker = task.goCmuRush(testPos[1],0, _, DSS_FLAG),
	match = "(LASCB)"
},

-- ["GoNewPos"] = {
-- 	switch = function()
-- 		if bufcnt(true,2000) then 
-- 			return "Defend"
-- 		end
-- 	end,

-- 	Leader = task.goCmuRush(1000,0),
-- 	Assister = task.goCmuRush(1000,1000),
-- 	Special = task.goCmuRush(1000,2000),
-- 	Center = task.goCmuRush(1000,3000),
-- 	Breaker = task.goCmuRush(1000,4000),

-- 	Goalie = task.zgoalie(),
-- 	-- Kicker = task.goCmuRush(testPos[1],0, _, DSS_FLAG),
-- 	match = "[LASCB]"
-- },


name = "TestOnlyGoalie",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
