local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick
local AFTER_KICK_FLAG = flag.allow_dss + flag.dodge_ball
local pass_pos = messi:freeKickPos()--flatPassPos();--flatShootPos();--chipPassPos();--chipShootPos();
pass_pos = pos.getFreeKickPos()()
local wait_pos = messi:freeKickWaitPos()
local fake_pos = pos.getOtherPos(2)() --messi:freeKickWaitPos()
local small_r  = 750
local line_x   = 300
local count    = 0
local Rcount   = 0
local dirFlag  = 1

local TO_TARGET_CNT = 0
local CHIP_CNT      = 0
local HOLDING_CNT   = 0
local FIX_CNT       = 0
local BUFFER_TIME   = 20
local FREEKICK_FLAG

local BACK_KICK   = false
local MIDDLE_KICK = false
local FREE_DEBUG  = true
local CAN_DIRECT_SHOOT = false
local TimeNotUsed = 0
local temp_pos = CGeoPoint:new_local(param.pitchLength / 4 + 500, 0)
local new_receiver_static = 0
local true_district = CGeoPoint:new_local(0,0)



local PASS_POS = function ()
	-- if pass_pos:x()>2200 then 
	-- 	return CGeoPoint:new_local(pass_pos:x()-200,pass_pos:y())
	-- end
	return pass_pos
end

local FAKE_PASS_POS = function()
	local x = pass_pos:x() +200
	local y = pass_pos:x() +200
	if pass_pos:x()<2200 then
		x = pass_pos:x() +500
		y = pass_pos:y() +500
	else
		x = pass_pos:x() -500
		y = pass_pos:y() -500
	end
	return CGeoPoint:new_local(x,y)
end

local drag_shoot_pos = function(name)

	return  function()
		X = player.posX(name)
		Y = player.posY(name)
		if Y > 0 then
			return CGeoPoint:new_local(X,2200)
		else
			return CGeoPoint:new_local(X,-2200)
		end
	end
	
end

local leader_pos = drag_shoot_pos("Leader")()
local special_pos = drag_shoot_pos("Special")()
local defender_pos = drag_shoot_pos("Defender")()

local drag_leader_pos = function()
	return leader_pos
end

local drag_special_pos = function()
	return special_pos
end

local drag_defender_pos = function()
	return defender_pos

end



local function FAKE_CIRCLE_PASS(number)
	return function()
		local flag = 0
		if ball.posY()>0 then
			flag = 1
		else
			flag = -1
		end
		if(ball.posX()<(param.pitchLength/2 - 1.2*param.penaltyDepth)) then
			local Goalpos = CGeoPoint(param.pitchLength/2,0)
			local waitpos = Goalpos + Utils.Polar2Vector(1800, flag*(-math.pi/2 -math.pi/6 - math.pi/12*number))
			return waitpos
		
		else 
			local Goalpos = CGeoPoint(param.pitchLength/2,0)
			local waitpos = Goalpos + Utils.Polar2Vector(1800, flag*(-math.pi/2 -math.pi/12 - math.pi/12*number))
			return waitpos

		end
	end
	
end

local x_ = math.random(1/5*param.pitchLength/2, 1/2*param.pitchLength/2)
local y_ = math.random(1/6*param.pitchWidth/2, 1/2*param.pitchWidth/2)


local function PASS_DISTRICTION()

	return function()
		local flag = 0
		if ball.posY()>0 then
			flag = -1
		else
			flag = 1
		end

		local pos = CGeoPoint:new_local(x_,y_*flag)
		pos = messi:freeKickPos()
		true_district = pos
		return pos 
	end
	
end

local FAKE_WAIT_POS = function ()
	return function()
		if ball.posX()<3300 and ball.posX()>0 then
			if ball.posY()>0  then
				return CGeoPoint:new_local(0,-500)
			else
				return CGeoPoint:new_local(0,500)
			end
		elseif ball.posX()>3300 then
			if ball.posY()>0  then
				return CGeoPoint:new_local(500,700)
			else
				return CGeoPoint:new_local(500,-700)
			end
		else
			if ball.posY()>0  then
				return CGeoPoint:new_local(-500,700)
			else
				return CGeoPoint:new_local(-500,-700)
			end
		end

	end
end 

local FAKE_POS = function()
	return fake_pos
end
local WAIT_POS = function ()
	return wait_pos
end

local receiverNum = function ()
    return messi:receiverNum()
end

local function fake_penalty_pos1(side)
	return CGeoPoint:new_local(1500,1000*side)
end

local function fake_penalty_pos2(side)
		return CGeoPoint:new_local(2200,1700*side)
end
-- local OtherPos0 = pos.getOtherPos(0)
-- local OtherPos1 = pos.getOtherPos(1)
-- local OtherPos2 = pos.getOtherPos(2)
-- local OtherPos3 = pos.getOtherPos(3)

local OtherPos0 = messi:otherPos(0)
local OtherPos1 = messi:otherPos(1)
local OtherPos2 = messi:otherPos(2)
local OtherPos3 = messi:otherPos(3)

-- local fake_wait_pos = CGeoPoint:new_local(0,0)
-- local true_pass_pos = CGeoPoint:new_local(0,1000)


-- if player.posY("Leader") > 0 then
-- 		dirFlag  = -1
-- 		fake_wait_pos = FAKE_WAIT_POS(-1)
-- 		true_pass_pos = PASS_DISTRICTION(-1)
	
-- 	-- else
-- 	-- 	dirFlag  = 1
-- 	-- 	fake_wait_pos = FAKE_WAIT_POS(dirFlag)
-- 	-- 	true_pass_pos = PASS_DISTRICTION(dirFlag)
-- end


local function freeKickDebug ()

	
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,1000), "dirFlag:"..dirFlag)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,1500), "nearestToBalldist:"..closestenemydist(PASS_DISTRICTION()())())
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,1800), "needchippass:"..needchippass(PASS_DISTRICTION()())())
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,2000), "nearestPosx:"..enemy.nearestToPos(PASS_DISTRICTION()()) - player.posX("Receiver"))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,2200), "dragposLeader:"..drag_shoot_pos("Leader")():x())
    debugEngine:gui_debug_msg(drag_shoot_pos("Leader")(), "dragposLeader")
    debugEngine:gui_debug_msg(drag_shoot_pos("Special")(), "dragposSpecial")
    debugEngine:gui_debug_msg(drag_shoot_pos("Defender")(), "dragposDefender")                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        

    
    debugEngine:gui_debug_msg(FAKE_WAIT_POS(dirFlag)(), "fake_wait_pos")
    debugEngine:gui_debug_msg(PASS_DISTRICTION(dirFlag)(), "true_pass_pos")

end

local initVariable = function()
	pass_pos = messi:freeKickPos()
	wait_pos = messi:freeKickWaitPos()
	if ball.posY() > 0 then
		dirFlag  = -1
	else
		dirFlag  = 1
	end
	fake_pos = pos.getOtherPos(2)()
	small_r  = 750
	line_x   = 550           -- 8 car: 400
	Rcount   = 0
	BACK_KICK     = false
	MIDDLE_KICK   = false
	CAN_DIRECT_SHOOT = false
	TO_TARGET_CNT = 0
	CHIP_CNT      = 0
	FIX_CNT       = 0
	HOLDING_CNT   = 0

	-- fake_wait_pos = FAKE_WAIT_POS(dirFlag)
	-- true_pass_pos = PASS_DISTRICTION(dirFlag)


	-- OtherPos0 = pos.getOtherPos(0)
	-- OtherPos1 = pos.getOtherPos(1)
	-- OtherPos2 = pos.getOtherPos(2)
	-- OtherPos3 = pos.getOtherPos(3)


	if wait_pos:x() < param.pitchLength / 6 then -- 0
		BACK_KICK = true
	elseif wait_pos:x() < param.pitchLength / 3 then -- param.pitchLength / 4 
		MIDDLE_KICK = true
	end
end
local function circlePosMove( number )
    return function ()
        return wait_pos + Utils.Polar2Vector(small_r +200*Rcount,math.pi*2/6*(number-3+dirFlag*(count-2)))
    end
end
local function linePos (number)
	return function ()
		-- if math.abs((wait_pos + Utils.Polar2Vector(line_x * (number - 1) , dirFlag * math.pi / 2)):x()) > param.pitchLength / 2 - param.penaltyWidth - 50
		-- and math.abs((wait_pos + Utils.Polar2Vector(line_x * (number - 1) , dirFlag * math.pi / 2)):y()) < param.pitchLength / 2  then
		-- 	return temp_pos + Utils.Polar2Vector(line_x * (number - 1) , dirFlag * math.pi / 2)
	 --  	end

		return pass_pos + Utils.Polar2Vector(line_x  , (number) * math.pi*2 / 3) --math.pi / 4 (pass_pos - fake_pos):dir() +
	end
end

function getBestreceiver()
	local new_receiver = receiverNum()
	if player.valid(new_receiver) then
		gRoleNum["Receiver"] = new_receiver
	end
	return new_receiver
end

function needchippass(point)
	return function()
		local enemydist = enemy.nearestToPointdist(point)
		if enemydist < 1500 then
			return 1
		else
			return 0
		end
	end
end

function closestenemydist(point)
	return function()
		local enemydist = enemy.nearestToPointdist(point)
		return enemydist
	end
end


local New_Pass_Pos = function() 
	return player.pos("Receiver")
end

local STOP_BALL_PLACE = true
local BP_FINISH = false
local KICKER_TASK = function(pos)
	return function()
		if cond.ballPlaceFinish() then
			BP_FINISH = true
		end
		if cond.ballPlaceUnfinish() then
			BP_FINISH = false
		end
		if cond.ourBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then
			debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
			return task.fetchBall(ball.placementPos,_,true)
		end

		if cond.theirBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then 
			return task.staticGetBall(pos, _, flag.free_kick + flag.allow_dss)
			-- return task.goCmuRush(CGeoPoint:new_local(-400, -400), player.toBallDir, _, DSS_FLAG)
		end

		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Static " .. (BP_FINISH and "T" or "F"),4)
		return task.staticGetBall(pos, _, flag.free_kick + flag.allow_dss + flag.our_ball_placement)
	end
end
local LEFTBACK_TASK = function ()
	return function ()
		-- return BACK_KICK and task.zback(2,2) or task.goCmuRush(linePos(2), player.toBallDir, _, DSS_FLAG)
		return BACK_KICK and task.zback(2,1) or task.goCmuRush(FAKE_POS_2, player.toBallDir, _, DSS_FLAG)
	end
end
local RIGHTBACK_TASK = function ()
	return function ()
		return BACK_KICK and task.zback(2,2) or MIDDLE_KICK and task.zback(1,1) or task.goCmuRush(linePos(3), player.toBallDir, _, DSS_FLAG)
	end
end


local function changeChipReceiver()
	local leader = messi:leaderNum()
	if leader ~= gRoleNum["Leader"] then
		gRoleNum["Receiver"] = leader
	end 
end 

gPlayTable.CreatePlay{

firstState = "initState",
["initState"] = {
	switch = function()
		initVariable()
		freeKickDebug()
		debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,1400), "ballY:"..ball.posY())
		
		if bufcnt(player.toTargetDist("Receiver")<50,1,20)then 
		
		
			return "GoLine"
		end
	end,
	Leader   = task.stop(),
	Receiver = task.zback(1,1),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(0)),
    Assister = task.goCmuRush(FAKE_CIRCLE_PASS(1)),
    Special = task.goCmuRush(FAKE_CIRCLE_PASS(2)),
    -- Assister = task.stop(),
    -- Special  = task.stop(),
    -- Defender = task.stop(),
    Goalie   = task.zgoalie(),

	match = "[LRASD]"
},

["GoLine"] = {
	switch = function()
		-- local flag_ = dirFlag
		-- initVariable()
		freeKickDebug()
		
		
		if bufcnt(
            player.toTargetDist("Assister") < 200 and 
            player.toTargetDist("Special")  < 200 and 
            player.toTargetDist("Defender") < 200 and 
            player.toTargetDist("Receiver") < 200
            
            ,10 ,200) then
			STOP_BALL_PLACE = true
			
		end
		if STOP_BALL_PLACE and not cond.ourBallPlace() and not cond.theirBallPlace() then
			return "Judge"
		end
	end,
	Leader   = KICKER_TASK(FAKE_PASS_POS),
	Receiver = task.goCmuRush(FAKE_WAIT_POS(), player.toBallDir, _, DSS_FLAG),
	-- Receiver = task.staticGetBall(WAIT_POS, _, flag.free_kick + flag.allow_dss),
	Assister = task.goCmuRush(FAKE_CIRCLE_PASS(0), player.toBallDir, _, DSS_FLAG),
	-- Special  = task.goCmuRush(fake_penalty_pos1(1), player.toBallDir, _, DSS_FLAG),
	-- Defender = task.goCmuRush(fake_penalty_pos1(-1), player.toBallDir, _, DSS_FLAG),
	Special = task.goCmuRush(FAKE_CIRCLE_PASS(1), player.toBallDir, _, DSS_FLAG),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(2), player.toBallDir, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
	match = "(L)[R][ASD]"
},

["Judge"] = {
	switch = function()

		freeKickDebug()

		if bufcnt(player.infraredCount("Leader") > 20 and player.toTargetDist("Receiver")<800, 1, 100) then
			-- if needchippass(PASS_DISTRICTION()()) then
			nearestPosx = enemy.nearestToPos(PASS_DISTRICTION()())
			if closestenemydist(PASS_DISTRICTION()())()<1300 or closestenemydist(player.pos("Receiver"))()<500 or ball.posX()<=-param.pitchLength/4 or player.toPointDist("Leader",PASS_DISTRICTION()())>3500 then 

				return "Waitchip"

			else 
				return "Waitflat"
		-- elseif bufcnt(player.infraredCount("Leader") > 20 and player.toTargetDist("Receiver")<150 and needchippass(PASS_DISTRICTION()()),1,100) then
		-- 		return "ChipPass"
			end
		end
	end,
	
	Leader   = task.staticGetBall(FAKE_WAIT_POS(), false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(FAKE_WAIT_POS(), player.toBallDir, _, DSS_FLAG),  -- ??? 
	Assister = task.goCmuRush(FAKE_CIRCLE_PASS(0), player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(FAKE_CIRCLE_PASS(1), player.toBallDir, _, DSS_FLAG),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(2), player.toBallDir, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
	match = "{LR}[ASD]"
},


["FixPass"] = {
	switch = function()

		freeKickDebug()

		if bufcnt(player.kickBall("Leader") and player.toBallDist("Leader")>100, 1, 100) then

			
			-- FIX_CNT = BACK_KICK and FIX_CNT * 0.4 or MIDDLE_KICK and FIX_CNT * 0.75 or FIX_CNT
			FIX_CNT = BACK_KICK and FIX_CNT * 0.35 or MIDDLE_KICK and FIX_CNT * 0.45 or FIX_CNT * 0.45
			FIX_CNT = 10
			-- fake_pos = CGeoPoint:new_local(pass_pos:x(), (param.penaltyWidth / 2 + 12) * -dirFlag)
			return "Fix"
		end
	end,
	-- Leader   = task.zget(PASS_POS, _, _, flag.kick +flag.chip + flag.dribble + flag.safe),
	Leader = task.zfreekick(PASS_DISTRICTION(), _, _, flag.kick  ),
	-- Leader   = task.zget(PASS_POS, _, _, flag.kick + flag.chip + flag.dribble + flag.safe),
	Receiver = task.goCmuRush(PASS_DISTRICTION(), player.toBallDir),
	-- Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG),
	Assister = task.goCmuRush(FAKE_CIRCLE_PASS(0), player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(FAKE_CIRCLE_PASS(1), player.toBallDir, _, DSS_FLAG),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(2), player.toBallDir, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
	match = "{LR}[ASD]"
},

["Waitflat"] = {
	switch = function()
		freeKickDebug()
		if  bufcnt(player.infraredCount("Leader") > 20, 10, 100) then

			return "FixPass"
		end
	end,
	-- Leader   = task.zget(PASS_POS, _, _, flag.kick + flag.dribble + flag.safe),
	Leader   = task.staticGetBall(PASS_DISTRICTION(), false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(PASS_DISTRICTION(), player.toBallDir),
	Assister = task.goCmuRush(FAKE_CIRCLE_PASS(0), player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(FAKE_CIRCLE_PASS(1), player.toBallDir, _, DSS_FLAG),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(2), player.toBallDir, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
	match = "{LR}[ASD]"
},

["Waitchip"] = {
	switch = function()
		freeKickDebug()
		if  bufcnt(player.infraredCount("Leader") > 20, 1, 100) then

			return "ChipPass"
		end
	end,
	-- Leader   = task.zget(PASS_POS, _, _, flag.kick + flag.dribble + flag.safe),
	Leader   = task.staticGetBall(PASS_DISTRICTION(), false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(PASS_DISTRICTION(), player.toBallDir),
	Assister = task.goCmuRush(FAKE_CIRCLE_PASS(0), player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(FAKE_CIRCLE_PASS(1), player.toBallDir, _, DSS_FLAG),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(2), player.toBallDir, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
	match = "{LR}[ASD]"
},

["ChipPass"] = {
	switch = function()
		freeKickDebug()
		if  bufcnt(player.kickBall("Leader") and player.toBallDist("Leader")>150 , 1, 100) then
			FIX_CNT = BACK_KICK and FIX_CNT * 0.35 or MIDDLE_KICK and FIX_CNT * 0.45 or FIX_CNT * 0.45
			-- FIX_CNT = 10
			return "Fix"
		end
	end,
	-- Leader   = task.zget(PASS_POS, _, _, flag.kick + flag.dribble + flag.safe),
	Leader   = task.zfreekick(PASS_DISTRICTION(), _, _, flag.kick + flag.chip ),
	Receiver = task.goCmuRush(PASS_DISTRICTION(), player.toBallDir),
	Assister = task.goCmuRush(FAKE_CIRCLE_PASS(0), player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(FAKE_CIRCLE_PASS(1), player.toBallDir, _, DSS_FLAG),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(2), player.toBallDir, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
	match = "{LR}[ASD]"
},

["Fix"] = {
	switch = function()

		freeKickDebug()

		-- getBestreceiver()
		-- gRoleNum["Receiver"] = new_receiver_static
		if bufcnt(true, FIX_CNT) then
			return "Shoot"
		end

	end,
	-- Leader   = task.zget(PASS_POS, _, _, flag.kick  + flag.dribble + flag.safe),
	Leader   = task.zfreekick(PASS_DISTRICTION(), _, _, flag.kick ),
	-- Receiver = task.stop(),
	Receiver = task.goCmuRush(PASS_DISTRICTION(), player.toBallDir),
	-- Receiver = task.staticGetBall(PASS_DISTRICTION(), false, flag.free_kick + flag.allow_dss),
	Assister = task.goCmuRush(FAKE_CIRCLE_PASS(0), player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(FAKE_CIRCLE_PASS(1), player.toBallDir, _, DSS_FLAG),
	Defender = task.goCmuRush(FAKE_CIRCLE_PASS(2), player.toBallDir, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
	match = "{LR}[ASD]"
},


["Shoot"] = {
	switch = function()
		freeKickDebug()
		local state = messi:nextState()
		-- if state == "GetBall" then
		-- 	return "finish"
		-- end
		if bufcnt(player.kickBall("Receiver"), 1,100) then
		    return "finish" 
		end
	end,
	Leader   = task.goCmuRush(drag_shoot_pos("Leader")),
	Receiver = task.zattack(_, _, _, flag.kick + flag.safe),--task.zget(_, _, _, flag.kick + flag.safe),
	Assister = task.zmarking("First"),
	-- Assister = task.goCmuRush(pos.getOtherPos(2), player.toBallDir, _, AFTER_KICK_FLAG),
	Special  = task.goCmuRush(drag_shoot_pos("Special")),
	Defender = task.goCmuRush(drag_shoot_pos("Defender")),
	Goalie   = task.zgoalie(),
	match = "{LR}[ASD]"
},

name = "TestFreeKick_6vs6_v3",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}