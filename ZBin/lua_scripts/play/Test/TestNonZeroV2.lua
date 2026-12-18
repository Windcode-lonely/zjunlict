local maxlength = 2520
local maxheight = 1440
local distance = 1080
local offside = 0
local vt = 2500
local avoiddistance = 250
local buffer1 = 310
local buffer2 = buffer1*2
local bufferlength = CVector:new_local(0, 2000)
local of = 95
local of2 = 140
local x1 = 500
local x2 = 850
local y = 400 
local radius1 = 300
local radius2 = 550
local Obstacle_Car = {}
local initPos = {
	CGeoPoint:new_local(1000, 0+offside),
	CGeoPoint:new_local(-1000,0+offside),
}
local testPos  = {
	CGeoPoint:new_local(-2000,0+offside),
	CGeoPoint:new_local(2000,0+offside),
	CGeoPoint:new_local(-4000,2500+offside),
	CGeoPoint:new_local(4000,-2500+offside),
}
local eightPos1 = {
	CGeoPoint:new_local(distance/2,-radius1+offside),
	CGeoPoint:new_local(-distance/2,radius2+offside),
	CGeoPoint:new_local(-distance/2,-radius2+offside),
	CGeoPoint:new_local(distance/2,radius1+offside),
}
local eightPos2 = {
	CGeoPoint:new_local(-distance/2,radius1+offside),
	CGeoPoint:new_local(distance/2,-radius2+offside),
	CGeoPoint:new_local(distance/2,radius2+offside),
	CGeoPoint:new_local(-distance/2,-radius1+offside),
}
local RushPos1 = {
	-- CGeoPoint:new_local(distance/2,-buffer2),
	-- CGeoPoint:new_local(-distance/2,buffer1),
	-- CGeoPoint:new_local(-distance/2-buffer1,0),
	-- CGeoPoint:new_local(-distance/2,-buffer1),
	-- CGeoPoint:new_local(distance/2,buffer2),
	-- CGeoPoint:new_local(distance/2+buffer2,0),
	CGeoPoint:new_local(x1,-y-of)+bufferlength,
	CGeoPoint:new_local(x2+of,0)+bufferlength,
	CGeoPoint:new_local(x1,y+of)+bufferlength,
	CGeoPoint:new_local(-of2,0)+bufferlength,
	CGeoPoint:new_local(-x1,-y+of)+bufferlength,
	CGeoPoint:new_local(-x2+of,0)+bufferlength,
	CGeoPoint:new_local(-x1,y-of)+bufferlength,
	CGeoPoint:new_local(-of2,0)+bufferlength
}

local RushPos2 = {
	-- CGeoPoint:new_local(-distance/2,buffer2),
	-- CGeoPoint:new_local(distance/2,-buffer1),
	-- CGeoPoint:new_local(distance/2+buffer1,0),
	-- CGeoPoint:new_local(distance/2,buffer1),
	-- CGeoPoint:new_local(-distance/2,-buffer2),
	-- CGeoPoint:new_local(-distance/2-buffer2,0),
	CGeoPoint:new_local(-x1,y+of)+bufferlength,
	CGeoPoint:new_local(-x2-of,0)+bufferlength,
	CGeoPoint:new_local(-x1,-y-of)+bufferlength,
	CGeoPoint:new_local(of2,0)+bufferlength,
	CGeoPoint:new_local(x1,y-of)+bufferlength,
	CGeoPoint:new_local(x2-of,0)+bufferlength,
	CGeoPoint:new_local(x1,-y+of)+bufferlength,
	CGeoPoint:new_local(of2,0)+bufferlength
}
local runVec = {
	CVector:new_local(-vt, 0),
	CVector:new_local(-vt, 0),
	CVector:new_local(vt, 0),
	CVector:new_local(vt, 0),
}

local P1table1 = {
	CVector:new_local(distance/2+radius1,radius1+offside),
	CVector:new_local(distance/2-radius1,-radius1+offside),
	CVector:new_local(-distance/2-radius2,radius2+offside),
	CVector:new_local(-distance/2+radius2,-radius2+offside)
}
local P2table2 = {
	CVector:new_local(-distance/2-radius1,-radius1+offside),
	CVector:new_local(-distance/2+radius1,radius1+offside),
	CVector:new_local(distance/2+radius2,-radius2+offside),
	CVector:new_local(distance/2-radius2,radius2+offside),
}
local P2table1 = {
	CVector:new_local(distance/2+radius1,-radius1+offside),
	CVector:new_local(-distance/2+radius2,radius2+offside),
	CVector:new_local(-distance/2-radius2,-radius2+offside),
	CVector:new_local(distance/2-radius1, radius1+offside),
}
local P1table2 = {
	CVector:new_local(-distance/2-radius1,radius1+offside),
	CVector:new_local(distance/2-radius2,-radius2+offside),
	CVector:new_local(distance/2+radius2,radius2+offside),
	CVector:new_local(-distance/2+radius1,-radius1+offside)
}
local EdgePoint = {
	CGeoPoint:new_local(-maxlength/2,maxheight/2+offside),
	CGeoPoint:new_local(-maxlength/2,-maxheight/2+offside),
	CGeoPoint:new_local(maxlength/2,-maxheight/2+offside),
	CGeoPoint:new_local(maxlength/2,maxheight/2+offside),
}
local Obstacle= {
	CGeoPoint:new_local(distance/2,0+offside),
	CGeoPoint:new_local(-distance/2,0+offside),
}
local Posindex = 2
local Posindex2 = 2
local Rushindex = 1
local vx = 600
local vy = 400
local vel1 = {
	CVector(vx, vy),
	CVector(-vx, vy),
	CVector(-vx,-vy),
	CVector(-vx,-vy),
	CVector(-vx, vy),
	CVector(vx, vy),
	CVector(vx,-vy),
	CVector(vx,-vy),
}
local vel2 = {
	CVector(-vx,-vy),
	CVector(vx,-vy),
	CVector(vx,vy),
	CVector(vx,vy),
	CVector(vx,-vy),
	CVector(-vx,-vy),
	CVector(-vx,-vy),
	CVector(-vx,-vy),
}
local dir1 = 0
local dir2 = 0
function runPos(i)
	return function ()
		local pos
		if i == 1 then
			pos = eightPos1[Posindex]
		else
			pos = eightPos2[Posindex2]
		end
		return pos
	end
end

function rushpos(i)
	return function ()
		local pos
		if i == 1 then
			pos = RushPos1[Rushindex]
		else
			pos = RushPos2[Rushindex]
		end
		return pos + bufferlength
	end
end

-- function init_obstacle()
-- 	exist_nums = {}
-- 	local tempPos
-- 	for i=0,param.maxPlayer-1 do
-- 		if vision:theirPlayer(i):Valid() then
-- 			tempPos =  vision:theirPlayer(i)::Pos()
-- 			if tempPos:x() < 2520/2 and tempPos:x() > -2520/2 then
-- 				table.insert(Obstacle_Car, tempPos)
-- 			end
-- 			append_side = -append_side
-- 		end
-- 	end
-- 	if table.getn(exist_nums) <= 0 then
-- 		print("Error : no robots in field?")
-- 	end
-- end

local switch = {
	[1] = function()
		if (player.posX("Kicker") < eightPos1[1]:x() and player.posY("Kicker") < 0) or (player.posX("Tier") > eightPos2[1]:x() and player.posY("Tier") > 0) then
			return true
		end
		return false
	end,
	[2] = function()
		if (player.posX("Kicker") < eightPos1[2]:x() and player.posY("Kicker") > 0) or (player.posX("Tier") > eightPos2[2]:x() and player.posY("Tier") < 0) then
			return true
		end
		return false
	end,
	[3] = function()
		if (player.posX("Kicker") > eightPos1[3]:x() and player.posY("Kicker") < 0) or (player.posX("Tier") < eightPos2[3]:x() and player.posY("Tier") > 0) then
			return true
		end
		return false
	end,
	[4] = function()
		if (player.posX("Kicker") > eightPos1[4]:x() and player.posY("Kicker") < 0) or (player.posX("Tier") < eightPos2[4]:x() and player.posY("Tier") < 0) then
			return true
		end
		return false
	end
}

function checkstates()
	return function()
		if player.toTargetDist("Kicker")<150 and player.toTargetDist("Tier")<150 then
			return true
		else
			return false
			-- return switch[Posindex]()
		end
	end
end

function runVel(i)
	return function ()
		local temp = Posindex
		local velocity
		if i == 1 then
			velocity = runVec[temp]
		else
			temp = Posindex2
			velocity = CVector:new_local(-runVec[temp]:x(), runVec[temp]:y())
		end
		return velocity
	end
end
function P1(i)
	return function ()
		local temp
		local pos
		if i == 1 then
			pos = P1table1[Posindex]
		else
			pos = P1table2[Posindex2]
		end
		return pos
	end
end
function P2(i)
	return function ()
		local temp
		local pos
		if i == 1 then
			temp = Posindex
			pos = P2table1[temp]
		else
			temp = Posindex2
			pos = P2table2[temp]
		end
		return pos
	end
end
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
local target_Vel = CVector:new_local(1000,1000)
local time = 50
local posx = -1000
local posy = 1000
local x = function()
	return posx
end
local y = function()
	return posy
end
local kickPos = function()
	local tempx = x()
	local tempy = y()
	return CGeoPoint:new_local(tempx, tempy)
end

gPlayTable.CreatePlay{

firstState = "init",
["init"] = {
	switch = function()
		-- debugEngine:gui_debug_line(testPos[3],testPos[4])
		if bufcnt(player.toTargetDist("Kicker")<100,time)then
			return "start"
		end
	end,
	Kicker = task.goCmuRush(initPos[1],0, _, DSS_FLAG, _, CVector:new_local(0,0)),
	Tier = task.goCmuRush(initPos[2],0,_,DSS_FLAG,_,CVector:new_local(0,0)),
	a = task.goCmuRush(initPos[1]+bufferlength,0, _, DSS_FLAG+flag.not_avoid_their_vehicle),
	b = task.goCmuRush(initPos[2]+bufferlength,0, _, DSS_FLAG+flag.not_avoid_their_vehicle),
	match = ""
},

["start"] = {
	switch = function()
		-- debugEngine:gui_debug_line(testPos[3],testPos[4])
		if bufcnt(player.toTargetDist("Kicker")<100,time) then
			return "eightRun"
		end
	end,
	Kicker = task.goCmuRush(eightPos1[1],0, _, DSS_FLAG, _, CVector:new_local(0,0)),
	Tier = task.goCmuRush(eightPos2[1],0,_,DSS_FLAG,_,CVector:new_local(0,0)),
	a = task.goCmuRush(RushPos1[1],0, _, DSS_FLAG+flag.not_avoid_their_vehicle),
	b = task.goCmuRush(RushPos2[1],0, _, DSS_FLAG+flag.not_avoid_their_vehicle),
	match = ""
},

["fetchball"] = {
	switch = function()
		-- debugEngine:gui_debug_line(testPos[3],testPos[4])
		if bufcnt(player.toTargetDist("Kicker")<150,time)then
			posx = (math.random()-0.5)*4000.0
		    posy = (math.random()-0.5)*4000.0
			return "init"
		end
	end,
	Kicker = task.fetchBall(kickPos,_,true),
	match = ""
},

["run"] = {
	switch = function()
		-- debugEngine:gui_debug_line(testPos[3],testPos[4])
		if bufcnt(player.toTargetDist("Kicker")<100,time) then
			return "init"
		end
	end,
	Kicker = task.goCmuRush(testPos[3], 0, _, DSS_FLAG, _, CVector:new_local(0,0)),
	match = ""
},

["eightRun"] = {
	switch = function()
		debugEngine:gui_debug_line(EdgePoint[1],EdgePoint[2])
		debugEngine:gui_debug_line(EdgePoint[2],EdgePoint[3])
		debugEngine:gui_debug_line(EdgePoint[3],EdgePoint[4])
		debugEngine:gui_debug_line(EdgePoint[1],EdgePoint[4])
		debugEngine:gui_debug_arc(Obstacle[1],90,0,360,3)
		debugEngine:gui_debug_arc(Obstacle[2],90,0,360,3)
		if checkstates()() then
			-- and bufcnt(player.velMod("Kicker")<20, 50)
			Posindex = (Posindex)%4+1
			Posindex2 = (Posindex2)%4+1
			-- if Posindex2 == 0 then
			-- 	Posindex2 = 4
			-- end
		end
	end,
	Kicker = task.goBezierRush(runPos(1), runVel(1), _, _, P1(1), P2(1)),
	Tier = task.goBezierRush(runPos(2), runVel(2), _, _, P2(2), P1(2)),
	-- a = task.runMultiPos(RushPos1, true, d, dir1, _, DSS_FLAG+flag.not_avoid_their_vehicle, vel1),
	-- b = task.runMultiPos(RushPos2, true, d, dir2, _, DSS_FLAG+flag.not_avoid_their_vehicle, vel2),
	match = ""
},

["Rushrun"] = {
	switch = function()
		debugEngine:gui_debug_line(EdgePoint[1],EdgePoint[2])
		debugEngine:gui_debug_line(EdgePoint[2],EdgePoint[3])
		debugEngine:gui_debug_line(EdgePoint[3],EdgePoint[4])
		debugEngine:gui_debug_line(EdgePoint[1],EdgePoint[4])
		debugEngine:gui_debug_arc(Obstacle[1],90,0,360,3)
		debugEngine:gui_debug_arc(Obstacle[2],90,0,360,3)
		if player.toTargetX("Kicker")<10 and player.toTargetX("Tier")<10 then
			-- and bufcnt(player.velMod("Kicker")<20, 50)
			Posindex = (Posindex)%6+1
			Posindex2 = (Posindex2-1)%6
			if Posindex2 == 0 then
				Posindex2 = 6
			end
		end
	end,
	Kicker = task.goCmuRush(rushpos(1),0, _, DSS_FLAG),
	Tier = task.goCmuRush(rushpos(2),0, _, DSS_FLAG),
	match = ""
},

name = "TestNonZeroV2",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}