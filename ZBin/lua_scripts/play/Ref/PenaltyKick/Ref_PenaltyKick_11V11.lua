--zak temp write for tech challenge
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.our_ball_placement
local  gInitKickDirection = 1
local  gKickDirection = 1
local  stateKeepNum0=0
local  stateKeepNum1=0
local  sign = 1 -- 如果這裡改成-1 請在 task.penaltyturn把w乘-1
local  targetPosX = param.goalWidth/2 - 100
local function getKickPos()
	local targetPos = CGeoPoint:new_local(param.pitchLength/2,gKickDirection*targetPosX * sign)
	return targetPos
end 

local function getAntiKickPos()
	local targetPos = CGeoPoint:new_local(param.pitchLength/2,-gKickDirection*targetPosX * sign)
	return targetPos
end 

local function calPredictFactor(goalieVelY)
	local gPredictFactor =10/60
	if goalieVelY>1000 then
		gPredictFactor = 10/60
	elseif goalieVelY>600 then
		gPredictFactor = 18/60
	elseif goalieVelY>300 then
		gPredictFactor = 6/60
	elseif goalieVelY>100 then
		gPredictFactor = 4/60
	end
	return gPredictFactor
end

local function generateKickDirection()
	local kickDirection=0
	local theirGoalieNum = skillUtils:getTheirGoalie()
	if theirGoalieNum==-1 then
		debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 900), string.format("no goalie"))
		return 1
	end
	local goalieY=enemy.posY(theirGoalieNum)
	--local goalieVelY=enemy.vel(theirGoalieNum):y()*2
	local lastGoalieY = vision:theirPlayer(vision:getLastCycle(),theirGoalieNum):Y()
	local lastLastGoalieY = vision:theirPlayer(vision:getLastCycle()-1,theirGoalieNum):Y()
	local lastGoalieVelY=goalieY-lastGoalieY
	local lastLastGoalieVelY=lastGoalieY-lastLastGoalieY
	local acc = lastGoalieVelY-lastLastGoalieVelY
	local goalieVelY=lastGoalieVelY+acc
	--local predictFactor=calPredictFactor(goalieVelY)
	predictFactor=1
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 900), string.format("goalieY %.2f", goalieY))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 1000), string.format("lastGoalieY %.2f",lastGoalieY))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 1100), string.format("lastLastGoalieY %.2f",lastLastGoalieY))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 1200), string.format("predictGoalPosY %.2f",goalieY+goalieVelY*predictFactor))
	if goalieVelY<100 then
		local predictGoalPosY=goalieY+goalieVelY*predictFactor
		if predictGoalPosY>50 then
			kickDirection=-1 * sign
		end
		if predictGoalPosY<0 then
			kickDirection=1 * sign
		end
	else
		local predictGoalPosY=goalieY+goalieVelY*predictFactor
		if predictGoalPosY>120 then
			kickDirection=-1 * sign
		end
		if predictGoalPosY<-50 then
			kickDirection=1 * sign
		end
	end
	return kickDirection
	
end

local DirInFrontOfBall = function()
	return (CGeoPoint:new_local(param.pitchLength/2,sign * targetPosX) - ball.pos()):dir()
end

local PosInFrontOfBall = function()
	return ball.pos() + Utils.Polar2Vector(-200,DirInFrontOfBall())
end


gPlayTable.CreatePlay{

firstState = "goto",

["goto"] = {
	switch = function ()
		math.randomseed(os.time()) 
		if cond.isNormalStart() then
			stateKeepNum0=math.random(0,30)
			return "getBall"
		end
	end,
	Leader   = task.goSpeciPos(PosInFrontOfBall,DirInFrontOfBall, DSS_FLAG),
	Middle   = task.goSpeciPos(CGeoPoint:new_local(3800,700),player.toBallDir,DSS_FLAG),
	Special  = task.goSpeciPos(CGeoPoint:new_local(3800,-700),player.toBallDir,DSS_FLAG),
    Center   = task.goSpeciPos(CGeoPoint:new_local(3500,0),player.toBallDir,DSS_FLAG),
	Breaker  = task.goSpeciPos(CGeoPoint:new_local(3500,1000),player.toBallDir,DSS_FLAG),
	Tier     = task.goSpeciPos(CGeoPoint:new_local(3500,-1000),player.toBallDir,DSS_FLAG),
	Receiver = task.goSpeciPos(CGeoPoint:new_local(3000,0),player.toBallDir,DSS_FLAG),
	Fronter  = task.zback(3,3),
	Defender = task.zback(3,2),
	Assister = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LMSCBTRFDA}"
},


["getBall"] = {
	switch = function ()
		if  bufcnt(true, 15+stateKeepNum0, 15+stateKeepNum0) then
			return "prepare"
		end
	end,
	Leader   = {SlowGetBall{pos = ball.pos, dir = player.toPointDir(CGeoPoint:new_local(param.pitchLength/2,targetPosX * sign))}},
	Middle   = task.goSpeciPos(CGeoPoint:new_local(3800,700),player.toBallDir,DSS_FLAG),
	Special  = task.goSpeciPos(CGeoPoint:new_local(3800,-700),player.toBallDir,DSS_FLAG),
    Center   = task.goSpeciPos(CGeoPoint:new_local(3500,0),player.toBallDir,DSS_FLAG),
	Breaker  = task.goSpeciPos(CGeoPoint:new_local(3500,1000),player.toBallDir,DSS_FLAG),
	Tier     = task.goSpeciPos(CGeoPoint:new_local(3500,-1000),player.toBallDir,DSS_FLAG),
	Receiver = task.goSpeciPos(CGeoPoint:new_local(3000,0),player.toBallDir,DSS_FLAG),
	Fronter  = task.zback(3,3),
	Defender = task.zback(3,2),
	Assister = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LMSCBTRFDA}"
},


["prepare"] = {
	switch = function ()
		if  bufcnt(player.infraredOn("Leader"),60+stateKeepNum1) then
			return "slowGoto"
		elseif  bufcnt(player.infraredOn("Leader") and generateKickDirection()==1,3) then
			return "direct"
		end
	end,
	Leader   = {SlowGetBall{pos = ball.pos, dir = player.toPointDir(CGeoPoint:new_local(param.pitchLength/2,targetPosX))}},
	Middle   = task.goSpeciPos(CGeoPoint:new_local(3800,700),player.toBallDir,DSS_FLAG),
	Special  = task.goSpeciPos(CGeoPoint:new_local(3800,-700),player.toBallDir,DSS_FLAG),
    Center   = task.goSpeciPos(CGeoPoint:new_local(3500,0),player.toBallDir,DSS_FLAG),
	Breaker  = task.goSpeciPos(CGeoPoint:new_local(3500,1000),player.toBallDir,DSS_FLAG),
	Tier     = task.goSpeciPos(CGeoPoint:new_local(3500,-1000),player.toBallDir,DSS_FLAG),
	Receiver = task.goSpeciPos(CGeoPoint:new_local(3000,0),player.toBallDir,DSS_FLAG),
	Fronter  = task.zback(3,3),
	Defender = task.zback(3,2),
	Assister = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LMSCBTRFDA}"
},


["slowGoto"] = {
	switch = function ()
		if  bufcnt(generateKickDirection()==1,3,20) then
			debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,2000),"generateKickDirection()==1")			
			return "direct"
		elseif bufcnt(generateKickDirection()==-1,3,20) then
			return "turn"
		elseif  bufcnt(generateKickDirection()==0,3,20) then
			debugEngine:gui_debug_msg(CGeoPoint:new_local(2000,2000),"generateKickDirection()==0")
			return "direct"
		end
	end,
	Leader   = {SlowGetBall{pos = ball.pos, dir = player.toPointDir(CGeoPoint:new_local(param.pitchLength/2,targetPosX))}},
	Middle   = task.goSpeciPos(CGeoPoint:new_local(3800,700),player.toBallDir,DSS_FLAG),
	Special  = task.goSpeciPos(CGeoPoint:new_local(3800,-700),player.toBallDir,DSS_FLAG),
    Center   = task.goSpeciPos(CGeoPoint:new_local(3500,0),player.toBallDir,DSS_FLAG),
	Breaker  = task.goSpeciPos(CGeoPoint:new_local(3500,1000),player.toBallDir,DSS_FLAG),
	Tier     = task.goSpeciPos(CGeoPoint:new_local(3500,-1000),player.toBallDir,DSS_FLAG),
	Receiver = task.goSpeciPos(CGeoPoint:new_local(3000,0),player.toBallDir,DSS_FLAG),
	Fronter  = task.zback(3,3),
	Defender = task.zback(3,2),
	Assister = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LMSCBTRFDA}"
},

["direct"] = {
	switch = function ()
		if  bufcnt( player.kickBall("Leader"), "normal", 10) then
		-- if  player.kickBall("Leader") then
			return "exit"
		end
	end,
	Leader   = task.zget(getAntiKickPos,_,_,flag.force_kick + flag.norush),
	Middle   = task.goSpeciPos(CGeoPoint:new_local(3800,700),player.toBallDir,DSS_FLAG),
	Special  = task.goSpeciPos(CGeoPoint:new_local(3800,-700),player.toBallDir,DSS_FLAG),
    Center   = task.goSpeciPos(CGeoPoint:new_local(3500,0),player.toBallDir,DSS_FLAG),
	Breaker  = task.goSpeciPos(CGeoPoint:new_local(3500,1000),player.toBallDir,DSS_FLAG),
	Tier     = task.goSpeciPos(CGeoPoint:new_local(3500,-1000),player.toBallDir,DSS_FLAG),
	Receiver = task.goSpeciPos(CGeoPoint:new_local(3000,0),player.toBallDir,DSS_FLAG),
	Fronter  = task.zback(3,3),
	Defender = task.zback(3,2),
	Assister = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LMSCBTRFDA}"
},

["turn"] = {
	switch = function ()
		print(3333)
		if  bufcnt(true, 19) then
		-- if  bufcnt(true, 20, 20) then
			return "kick"
		end
	end,
	Leader   = task.penaltyTurn(_, false),
	Middle   = task.goSpeciPos(CGeoPoint:new_local(3800,700),player.toBallDir,DSS_FLAG),
	Special  = task.goSpeciPos(CGeoPoint:new_local(3800,-700),player.toBallDir,DSS_FLAG),
    Center   = task.goSpeciPos(CGeoPoint:new_local(3500,0),player.toBallDir,DSS_FLAG),
	Breaker  = task.goSpeciPos(CGeoPoint:new_local(3500,1000),player.toBallDir,DSS_FLAG),
	Tier     = task.goSpeciPos(CGeoPoint:new_local(3500,-1000),player.toBallDir,DSS_FLAG),
	Receiver = task.goSpeciPos(CGeoPoint:new_local(3000,0),player.toBallDir,DSS_FLAG),
	Fronter  = task.zback(3,3),
	Defender = task.zback(3,2),
	Assister = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LMSCBTRFDA}"
},

["kick"] = {
	switch = function ()
		if  bufcnt( player.kickBall("Leader"), "normal", 10) then
		-- if  player.kickBall("Leader") then
			return "exit"
		end
	end,
	Leader   = task.zget(getKickPos,_,_,flag.force_kick+flag.norush),
	Middle   = task.goSpeciPos(CGeoPoint:new_local(3800,700),player.toBallDir,DSS_FLAG),
	Special  = task.goSpeciPos(CGeoPoint:new_local(3800,-700),player.toBallDir,DSS_FLAG),
    Center   = task.goSpeciPos(CGeoPoint:new_local(3500,0),player.toBallDir,DSS_FLAG),
	Breaker  = task.goSpeciPos(CGeoPoint:new_local(3500,1000),player.toBallDir,DSS_FLAG),
	Tier     = task.goSpeciPos(CGeoPoint:new_local(3500,-1000),player.toBallDir,DSS_FLAG),
	Receiver = task.goSpeciPos(CGeoPoint:new_local(3000,0),player.toBallDir,DSS_FLAG),
	Fronter  = task.zback(3,3),
	Defender = task.zback(3,2),
	Assister = task.zback(3,1),
	Goalie   = task.zgoalie(),
	match    = "{LMSCBTRFDA}"
},

name = "Ref_PenaltyKick_11V11",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}