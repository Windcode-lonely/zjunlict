testPos = {
    CGeoPoint:new_local(-500,0),
    CGeoPoint:new_local(-6050,0),
    CGeoPoint:new_local(3000,-100),
    CGeoPoint:new_local(3000,400),
    CGeoPoint:new_local(3000,-400)
}

local a_num = 14
local b_num = 13
local c_num = 12
local d_num = 11
local e_num = 10
local f_num = 9

local a = function()
	return a_num
end

local b = function()
	return b_num
end

local c = function()
	return c_num
end

local d = function()
	return d_num
end

local e = function()
	return e_num
end

local f = function()
	return f_num
end


local getGuardPos = function()
	return function ()
		return enemy.pos(15) + Utils.Polar2Vector(-830,(enemy.pos(15) - testPos[2]):dir())
	end
end

local getGuardDir = function()
	return function ()
		return enemy.velDir(15) + math.pi
	end
end

local getStaticGuardPos = function(num)
	local ipos = CGeoPoint:new_local(0,0)
	if num == 14 or num == "a" then
		ipos = CGeoPoint:new_local(0,430*3)
	elseif num == 13 or	num == "b" then
		ipos = CGeoPoint:new_local(0,430*2)
	elseif num == 12 or num == "c" then
		ipos = CGeoPoint:new_local(0,430)
	elseif num == 11 or num == "d" then
		ipos = CGeoPoint:new_local(0,-430)
	elseif num == 10 or num == "e" then
		ipos = CGeoPoint:new_local(0,-430*2)
	elseif num == 9 or num == "f" then
		ipos = CGeoPoint:new_local(0,-430*3)
	end
	return ipos;
end

local getValidPlayerNum = function()
	local validPlayerNum = 0
	for i = 1,15 do
		if player.valid(i) then
			validPlayerNum = validPlayerNum + 1
		end
	end
	return validPlayerNum
end

gPlayTable.CreatePlay{

firstState = "wait",

["wait"] = {
	switch = function()
		if bufcnt((enemy.pos(15) - ball.pos()):mod() < 8000,60) then
            return "guard"
		end
	end,
    Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
	[a] = task.goCmuRush(getStaticGuardPos("a"),player.toBallDir("a")),
	[b] = task.goCmuRush(getStaticGuardPos("b"),player.toBallDir("b")),
	[c] = task.goCmuRush(getStaticGuardPos("c"),player.toBallDir("c")),
	[d] = task.goCmuRush(getStaticGuardPos("d"),player.toBallDir("d")),
	[e] = task.goCmuRush(getStaticGuardPos("e"),player.toBallDir("e")),
	[f] = task.goCmuRush(getStaticGuardPos("f"),player.toBallDir("f")),
	match = ""
},

["guard"] = {
	switch = function()
		if bufcnt(ball.toOurGoalDist() < 2500 or enemy.posX(15) < 0 or (enemy.pos(15) - ball.pos()):mod() < 150,50) then
            return "reset"
		end
	end,
    -- Kicker = task.zattack(testPos[2],_,_,flag.kick),
	-- Kicker = task.goCmuRush(getGuardPos(),getGuardDir()),
	Kicker = task.zmarking(getGuardPos()),
	[a] = task.goCmuRush(getStaticGuardPos("a"),player.toBallDir("a")),
	[b] = task.goCmuRush(getStaticGuardPos("b"),player.toBallDir("b")),
	[c] = task.goCmuRush(getStaticGuardPos("c"),player.toBallDir("c")),
	[d] = task.goCmuRush(getStaticGuardPos("d"),player.toBallDir("d")),
	[e] = task.goCmuRush(getStaticGuardPos("e"),player.toBallDir("e")),
	[f] = task.goCmuRush(getStaticGuardPos("f"),player.toBallDir("f")),
	match = ""
},

["reset"] = {
	switch = function()
		if bufcnt(player.toTargetDist("Kicker") < 50,60) then
            return "wait"
		end
	end,
    Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
	[a] = task.goCmuRush(getStaticGuardPos("a"),player.toBallDir("a")),
	[b] = task.goCmuRush(getStaticGuardPos("b"),player.toBallDir("b")),
	[c] = task.goCmuRush(getStaticGuardPos("c"),player.toBallDir("c")),
	[d] = task.goCmuRush(getStaticGuardPos("d"),player.toBallDir("d")),
	[e] = task.goCmuRush(getStaticGuardPos("e"),player.toBallDir("e")),
	[f] = task.goCmuRush(getStaticGuardPos("f"),player.toBallDir("f")),
	match = ""
},


-- ["init"] = {
-- 	switch = function()
-- 		if player.toBallDist(passer_number) > player.toBallDist(kicker_number) then
-- 			switchrole()
-- 		end
-- 		return "fetch"
-- 	end,
-- 	match = ""
-- },

-- ["fetch"] = {
-- 	switch = function()
-- 		local dis1 = player.pos(passer_number):dist(testPos[3])
-- 		local dis2 = player.pos(passer_number):dist(testPos[4])
-- 		-- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,2000),testPos[2].x() .. " " .. testPos[2].y())
-- 		if bufcnt(dis1<200 or dis2 < 200, 40) then
-- 			return "pass"
-- 		end
-- 	end,
-- 	[passer] = task.fetchBall(getWaitPos(),_,true),
-- 	[kicker] = task.goCmuRush(getKickPos(),getWaitDir()),
-- 	match = ""
-- },

-- ["pass"] = {
-- 	switch = function()
-- 		if player.kickBall(passer_number) then
-- 			return "shoot"
-- 		end
-- 		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
-- 			debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
-- 			return "init"		
-- 		end
-- 	end,
-- -- zget(target, waitpos, p, f,freekickflag, precision)
-- 	[passer] = task.zget(getTarget(),_,getPassVel(),getFlag(),_,1),
-- 	[kicker] = task.goCmuRush(getKickPos(),getWaitDir()),
-- 	match = ""
-- },

-- ["shoot"] = {
-- 	switch = function()
-- 		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
-- 			debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
-- 			return "init"
-- 		end
-- 	end,
-- 	[passer] = task.stop(),
-- 	[kicker] = task.zget(testPos[1],_,_,flag.kick,_,1),
-- 	match = ""
-- },

name = "TestMarking",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}