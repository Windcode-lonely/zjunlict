local testAxis = 2 --1:x; 2:y; 3:-x; 4:z
local testDir = {
	0,
	math.pi/2,
	math.pi,
	0
}
local acc = 3000

local w = 10
local maxw = 0
local sumw = 0
local maxv = 0
local sumv = 0
local testCnt = 0

local drawDebug = function()
	if testAxis == 4 then
		debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1200),"W: "..w)
		debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1000),"MAXW: "..maxw)
		debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,800),"AVERAGEW: "..sumw / testCnt)
	else
		debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1000),"MAXV: "..maxv)
		debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,800),"AVERAGEV: "..sumv / testCnt)
	end
end

local getW = function()
	return function()
		return w
	end
end

gPlayTable.CreatePlay{
firstState = "initState",

["initState"] = {
	switch = function()
		return "fetch"
	end,
	Kicker = task.stop(),
	--match = "{C}"
	match = ""
},

["fetch"] = {
	switch = function()
		if ball.toPointDist(CGeoPoint:new_local(-3000,0)) < 100 then
			return "wait"
		end
		drawDebug()
	end,
	Kicker = task.fetchBall(CGeoPoint:new_local(-3000,0),_,true),
	--match = "{C}"
	match = ""
},

["wait"] = {
	switch = function()
		if bufcnt(true, 75) then
			return "test"..(testAxis == 4 and "w" or "v")
		end
		drawDebug()
	end,
	Kicker = task.goCmuRush(CGeoPoint:new_local(-3000,0),testDir[testAxis],_,_,1,_),
	--match = "{C}"
	match = ""	
},

["testv"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10) then
			maxv = player.velMod("Center")
			sumv = sumv + maxv
			testCnt = testCnt + 1
			return "fetch"
		end
		if player.toPointDist("Center", CGeoPoint:new_local(3000,0)) < 100 then
			sumv = sumv + maxv
			testCnt = testCnt + 1
			return "fetch"
		end
		if not ball.inFieldCheck(500) then
			return "emergencyStop"
		end
		if player.velMod("Center") > maxv then
			maxv = player.velMod("Center")
		end
		drawDebug()
	end,
	Kicker = task.goCmuRush(CGeoPoint:new_local(3000,0),testDir[testAxis],acc,_,1,_),
    --	match = "{C}"
	match = ""
},

["testw"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10) then
			sumw = sumw + maxw
			testCnt = testCnt + 1
			w = w - 1
			return "fetch"
		elseif bufcnt(true, 20) then
			maxw = w
			w = w + 0.1
			return "testw"
		end
		drawDebug()
	end,
	Kicker = task.openSpeed(_,_,getW(),_,_,flag.dribble,_,_),
	--match = "{C}"
	match = ""
},

["emergencyStop"] = {
	switch = function()
		if bufcnt(true, 300) then
			return "initState"
		end
	end,
	Kicker = task.stop(),
	--match = "{C}"
	match = ""
},

name = "TestHoldBall",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}