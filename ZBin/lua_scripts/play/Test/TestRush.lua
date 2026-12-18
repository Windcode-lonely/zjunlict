
----------------

local passer_number = 0
local kicker_number = 6

----------------
local testPos  = {
	CGeoPoint:new_local(6050,0),
	CGeoPoint:new_local(3000,0),
	-- wait pos pass car
	CGeoPoint:new_local(-4000,2400),
	CGeoPoint:new_local(-4000,-2400),
	-- target pos
	CGeoPoint:new_local(0,0), -- 0 1000
	CGeoPoint:new_local(0,-0), -- 0 -1000
	-- wait pos getball car
	CGeoPoint:new_local(-2500,2800),
	CGeoPoint:new_local(-2500,-2800),

	-- wait pos fetchball car
	CGeoPoint:new_local(0,0),


}

local index = 1
local centerPos = {
	CGeoPoint:new_local(0,0),
	CGeoPoint:new_local(-1800,-1000),
	CGeoPoint:new_local(-1800,1000),
	CGeoPoint:new_local(-1800,0),
	CGeoPoint:new_local(-2500,0),
	CGeoPoint:new_local(-2500,1000),
}


local getTarget = function()
	-- return player.pos(kicker_number)
	if player.posY(passer_number)>0 then
		return testPos[5]
	else
		return testPos[6]
	end
end

local function CanPass()
	local target = getTarget()
	local dif = (target - player.pos(passer_number)):dir() - player.dir(passer_number)
	if dif < -0.2 or dif > 0.2 or player.rotVel(passer_number)>0.1 then
		return false
	end
	return true
end  

local getFlag = function()
	return function()
		if CanPass() == true then
			return flag.kick
		else
			return flag.safe + flag.dribble + flag.rush + flag.allow_dss
		end
	end
end
local fixPos = function(pos)
	if (pos-ball.pos()):mod() < 500 then
		debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1200),"pos2 changed",3)
		local ball2medir = (pos - ball.pos()):dir()
		return pos + Utils.Polar2Vector(500, Utils.Normalize(ball2medir))
	else
		return pos
	end
end
local getWaitPos = function(num)
	return function()
		if num == 0 then
			if player.posY(passer_number)>0 then
				return testPos[3]
			else
				return testPos[4]
			end
		elseif num == 1 then
			if player.posY(passer_number)>0 then
				return fixPos(testPos[7])
			else
				return fixPos(testPos[8])
			end
		elseif num == 2 then
			return _
		end
	end
end

local getCenter = function()
	return function()
		return centerPos[index]
	end
end

local getWaitDir = function()
	return function()
		-- return player.toBallDir(kicker_number)
		-- return 0
		-- return -math.pi
		if player.posY(kicker_number)>0 then
			return -math.pi/4
		else
			return math.pi/4
		end
	end
end

local switchrole = function()
	local num_dif = passer_number - kicker_number
	passer_number = passer_number - num_dif
	kicker_number = kicker_number + num_dif
end

local passer = function()
	return passer_number
end

local kicker = function()
	return kicker_number
end

function getPassVel()
	return 2500 --real
	-- return 5000 --sim
end

local TEST_MODE = "fast"

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
		if player.toBallDist(passer_number) > player.toBallDist(kicker_number) then
			switchrole()
		end
		if TEST_MODE == "static" then
			return "fetch_center"
		elseif TEST_MODE == "fast" then
			return "fetch"
		end
	end,
	match = ""
},

["fetch"] = {
	switch = function()
		local dis1 = player.pos(passer_number):dist(testPos[3])
		local dis2 = player.pos(passer_number):dist(testPos[4])
		debugEngine:gui_debug_msg(CGeoPoint:new_local(0,2000),param.pitchLength)
		if bufcnt(dis1<200 or dis2 < 200, 40) then
			return "pass"
		end
	end,
	[passer] = task.fetchBall(getWaitPos(0),_,true),
	[kicker] = task.goCmuRush(getWaitPos(1),getWaitDir()),
	match = ""
},

["fetch_center"] = {
	switch = function()
		local target = getCenter()
		local dis = player.pos(passer_number):dist(target())
		if bufcnt(dis< 200, 40) then
			index = (index % #centerPos) + 1
			return "go_side"
		end
	end,
	[passer] = task.fetchBall(getCenter(),_,true),
	[kicker] = task.goCmuRush(getWaitPos(1),getWaitDir()),
	match = ""
},

["go_side"] = {
	switch = function()
		-- if bufcnt(player.toTargetDist(passer_number) < 200, 40) then
		-- 	return "getball"
		-- end
		local dis1 = player.pos(passer_number):dist(testPos[3])
		local dis2 = player.pos(passer_number):dist(testPos[4])
		debugEngine:gui_debug_msg(CGeoPoint:new_local(0,2000),param.pitchLength)
		if bufcnt(dis1<200 or dis2 < 200, 40) then
			return "getball"
		end
	end,
	[passer] = task.goCmuRush(getWaitPos(0),0),
	[kicker] = task.goCmuRush(getWaitPos(1),getWaitDir()),
	match = ""
},

["pass"] = {
	switch = function()
		if bufcnt(player.kickBall(passer_number),5) then
			return "getball"
		end
	end,
-- zget(target, waitpos, p, f,freekickflag, precision)
	[passer] = task.zget(getTarget,_,getPassVel(),getFlag(),_,1),
	[kicker] = task.goCmuRush(getWaitPos(1),getWaitDir()),
	match = ""
},
["getball"] = {
	switch = function()
		if bufcnt(player.infraredOn(kicker_number), 100) then
			return "init"
		end
	end,
	[passer] = task.stop(),
	[kicker] = task.zget(),
	match = ""
},

name = "TestRush",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}