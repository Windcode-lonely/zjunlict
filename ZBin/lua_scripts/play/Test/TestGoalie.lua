local shootpos = CGeoPoint:new_local(1500, 0)
local canshoot = false

local SHOOT_TARGET = function()
	return messinew:getShootTarget()
end

local LEADER_TASK = function()
	if player.kickBall("Kicker") then
		x = math.random() * 1000 + 2500
		y = (math.random() - 0.5) * 4000
		shootpos = CGeoPoint:new_local(x, y)
	end
	if bufcnt(ball.toPointDist(shootpos) < 200, 100) then
		canshoot = true
	end
	if player.kickBall("Kicker") then
		canshoot = false
	end
	debugEngine:gui_debug_msg(shootpos, "Target", 2)
	if canshoot then
		return task.zget(SHOOT_TARGET,_, 7000,flag.kick) ---task.zbreak(CGeoPoint:new_local(6000, 0))
	end
	if ball.toPointDist(shootpos) > 200 and not ball.inTheirPenaltyCheck(0) then
		return task.fetchBall(shootpos,0,true)
	end
	
	return task.stop()
end

local LEADER_TASK_ONETEAM = function()
	if player.kickBall("Kicker") then
		x = math.random() * 1000 - 2500
		y = (math.random() - 0.5) * 4000
		shootpos = CGeoPoint:new_local(x, y)
	end
	if bufcnt(ball.toPointDist(shootpos) < 200, 100) then
		canshoot = true
	end
	if player.kickBall("Kicker") then
		canshoot = false
	end
	debugEngine:gui_debug_msg(shootpos, "Target", 3)
	if canshoot then
		return task.zget(CGeoPoint:new_local(-6000, 0), _, 6500, flag.kick + flag.safe + flag.norush) -- task.zbreak(CGeoPoint:new_local(-6000, 0))
	end
	if ball.toPointDist(shootpos) > 200 and not ball.inOurPenaltyCheck(0) then 
		return task.fetchBall(shootpos,0,true)
	end
	
	return task.stop()
end

gPlayTable.CreatePlay{

firstState = IS_YELLOW and "defense" or "defense",

["defense"] = {
	switch = function()
	end,
	Goalie = task.zgoalie(_,1800,flag.kick+flag.chip),
	-- Kicker = LEADER_TASK_ONETEAM,
	-- a = task.siuuuBack(4),
	-- b = task.siuuuBack(4),
	-- c = task.siuuuBack(4),
	-- d = task.siuuuBack(4),
	-- a = task.zback(3, 1),
	-- b = task.zback(3, 2),
	-- c = task.zback(3, 3),
	-- b = task.siuuuBack(3),
	-- d = task.siuuuBack(4),
	-- c = task.zmarking("Zero",_,getAttackerNum(0)),
	-- e = task.zmarking("First"),
	-- d = task.zget(),
	match = ""
},
["attack1"] = {
	switch = function()
	end,
	-- Kicker = LEADER_TASK,
	Kicker = LEADER_TASK,
	match = ""
},


name = "TestGoalie",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999

}