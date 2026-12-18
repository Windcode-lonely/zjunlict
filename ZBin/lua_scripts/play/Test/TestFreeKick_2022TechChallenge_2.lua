local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick
local AFTER_KICK_FLAG = flag.allow_dss + flag.dodge_ball
local pass_pos = messi:freeKickPos();--flatPassPos();--flatShootPos();--chipPassPos();--chipShootPos();
local wait_pos = messi:freeKickWaitPos() --messi:freeKickWaitPos()
local fake_pos = pos.getOtherPos(2)() --CGeoPoint:new_local(440, 180)
local fake_pos_2 = pos.getOtherPos(3)()
local small_r  = 750
local line_x   = 300
local count    = 0
local Rcount   = 0
local dirFlag  = 1
local TO_TARGET_CNT = 0
local CHIP_CNT      = 0
local HOLDING_CNT   = 50
local FIX_CNT       = 0
local BUFFER_TIME   = 20
local FREEKICK_FLAG
local BACK_KICK   = false
local MIDDLE_KICK = false
local FREE_DEBUG  = true
local CAN_DIRECT_SHOOT = false
local TimeNotUsed = 0
local temp_pos = CGeoPoint:new_local(param.pitchLength / 4 + 500, 0)

local PASS_POS = function ()
	return pass_pos
end
local WAIT_POS = function ()
	return wait_pos
end
local FAKE_POS = function ()
	return fake_pos
end
local FAKE_POS_2 = function ()
	return fake_pos_2
end


local initVariable = function()
	pass_pos = messi:freeKickPos()
	wait_pos = messi:freeKickWaitPos()
	if pass_pos:y() > 0 then
		dirFlag  = 1
	else
		dirFlag  = -1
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

		return wait_pos + Utils.Polar2Vector(line_x * (number - 1) , dirFlag * math.pi / 2) --math.pi / 4 (pass_pos - fake_pos):dir() +
	end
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
		return BACK_KICK and task.zback(2,1) or task.goCmuRush(linePos(2), player.toBallDir, _, DSS_FLAG)
	end
end
local RIGHTBACK_TASK = function ()
	return function ()
		return BACK_KICK and task.zback(2,2) or MIDDLE_KICK and task.zback(1,1) or task.goCmuRush(linePos(3), player.toBallDir, _, DSS_FLAG)
	end
end
function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel() 
        end

        return messi:passVel() 
    end
    return vel
end



local function freeKickDebug ()
	if not FREE_DEBUG then
		return nil
	end
	if STOP_BALL_PLACE then
		debugEngine:gui_debug_msg(ball.pos(),"Ready",7)
	else
		debugEngine:gui_debug_msg(ball.pos(),"Preparing",1)
	end
	local ballmove = cond.ballMoved()
	local needkick = messi:needKick()
	local dist = player.toBallDist("Leader")
    debugEngine:gui_debug_msg(wait_pos, "FREE")
	debugEngine:gui_debug_msg(pass_pos, "SHOOT")
	debugEngine:gui_debug_msg(fake_pos, "FAKE")
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-400, -400) * (IS_RIGHT and -1 or 1), "toTargetTime: "..TO_TARGET_CNT.. "  chipTime: ".. CHIP_CNT.."  fixTime: "..FIX_CNT)
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-400, -500) * (IS_RIGHT and -1 or 1), "ballmoved: "..tostring(ballmove))
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000, -500), "iskicked? "..tosrting(player.kickBall("Leader")))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-400, -600), "iskicked? "..tostring(needkick))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-400, -700), "toBallDist "..tostring(dist))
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
		STOP_BALL_PLACE = false
		BP_FINISH = false
		initVariable()
		freeKickDebug()
		return "GoLine"
	end,
	Leader   = task.stop(),
	Receiver = task.stop(),
    Assister = task.stop(),
    --Goalie   = task.zgoalie(),
	match = "[LRA]"
},
-- ["GoCircle"] = { --用的时候需要仿照goline修改
-- 	switch = function()
-- 		freeKickDebug()
-- 		if bufcnt(
-- 			player.toTargetDist("Assister") <20 and 
-- 			player.toTargetDist("Fronter")  <20 and 
-- 			player.toTargetDist("Special")  <20 and 
-- 			player.toTargetDist("Defender") <20 and 
-- 			player.toTargetDist("Middle")   <20 and
-- 			player.toTargetDist("Receiver") <20
-- 			,20) then
-- 			pass_pos = messi:freeKickPos()
-- 			fake_pos = pos.getOtherPos(2)()
-- 			small_r = 280
-- 			return "comfirmReceiver"
-- 		end
-- 	end,
-- 	Leader   = KICKER_TASK(WAIT_POS),
-- 	Receiver = task.goSpeciPos(circlePosMove(6),player.toPointDir(WAIT_POS)),
--     Assister = task.goSpeciPos(circlePosMove(1),player.toPointDir(WAIT_POS)),
--     Middle   = task.goSpeciPos(circlePosMove(2),player.toPointDir(WAIT_POS)),
--     Fronter  = task.goSpeciPos(circlePosMove(3),player.toPointDir(WAIT_POS)),
--     Special  = task.goSpeciPos(circlePosMove(4),player.toPointDir(WAIT_POS)),
--     Defender = task.goSpeciPos(circlePosMove(5),player.toPointDir(WAIT_POS)),
--     Goalie   = task.zgoalie(),
-- 	match = "(L)[RAMFSD]"
-- },
["GoLine"] = {
	switch = function()
		freeKickDebug()
		if bufcnt(
            player.toTargetDist("Assister") < 200 and 
            player.toTargetDist("Leader")  < 200 and 
            -- player.toTargetDist("Defender") < 200 and 
            player.toTargetDist("Receiver") < 200
            ,20 ,100) then
			STOP_BALL_PLACE = true
		end
		if STOP_BALL_PLACE and not cond.ourBallPlace() and not cond.theirBallPlace() then
			pass_pos = messi:freeKickPos()
			if pass_pos:y() > 0 then
				dirFlag  = 1
			else
				dirFlag  = -1
			end
			fake_pos = pos.getOtherPos(2)()
			-- fake_pos = CGeoPoint:new_local(pass_pos:x(), pass_pos:y() + ball.posY() > 0 and -200 or 200)
			line_x   = 800
			local rush_dist = BACK_KICK and 500 or MIDDLE_KICK and 1500 or 1000
			if wait_pos:y() > 0 then
				wait_pos = wait_pos + Utils.Polar2Vector(rush_dist, math.pi * (-1 / 4))
			else
				wait_pos = wait_pos + Utils.Polar2Vector(rush_dist, math.pi * ( 1 / 4))
			end
			return "comfirmReceiver"
		end
	end,
	Leader   = KICKER_TASK(PASS_POS),
	Receiver = task.goCmuRush(PASS_POS, player.toBallDir, _, DSS_FLAG),
	-- Receiver = task.staticGetBall(WAIT_POS, _, flag.free_kick + flag.allow_dss),
	Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG),
	--Goalie   = task.zgoalie(),
	match = "(L)[RA]"
},
["comfirmReceiver"] = {
	switch = function()
		freeKickDebug()
		if bufcnt(true, 1) then
			return "Judge"
		end
	end,
	Leader   = task.staticGetBall(PASS_POS),
	Receiver = task.goCmuRush(PASS_POS, player.toTheirGoalDir, _, DSS_FLAG),
	Assister = task.continue(),
	--Goalie   = task.zgoalie(),
	match = "{L}[R][A]"
},
["Judge"] = {
	switch = function()
		freeKickDebug()
		CAN_DIRECT_SHOOT = messi:canDirectKick()
		print("canshoot: ", CAN_DIRECT_SHOOT)
		if bufcnt(player.infraredCount("Leader") > 20 and player.toTargetDist("Receiver")<150, 1, 100) then --bufcnt(player.toBallDist("Leader") < 12, 50, 100)
			BUFFER_TIME = BACK_KICK and 10 or MIDDLE_KICK and 15 or 20
			TO_TARGET_CNT = player.toTargetTime(PASS_POS, "Receiver") + BUFFER_TIME
			CHIP_CNT = cp.toTargetTime(PASS_POS)
			if CAN_DIRECT_SHOOT then
				return "DirectKick"
			elseif TO_TARGET_CNT > CHIP_CNT then
				HOLDING_CNT = TO_TARGET_CNT - CHIP_CNT
				return "Holding"
			else 
				return "FixPass"
			end
		end
	end,
	-- Leader   = task.slowGetBall(PASS_POS, flag.dribble, false),


	Leader   = task.staticGetBall(PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(PASS_POS, player.player.toTheirGoalDir),
	Assister = task.continue(),
	--Goalie   = task.zgoalie(),
	match = "{LR}[A]"
},
["DirectKick"] = {
	switch = function()
		freeKickDebug()
		if bufcnt(player.kickBall("Leader"), 1,150) then
		    return "finish" 
		end
	end,
	Leader   = task.zget(_, _, _, flag.kick + flag.safe + flag.norush),
	Receiver = task.zsupport(),
	Assister = task.zmarking("First"),
	-- Middle   = task.zmarking("Second"),
	-- Fronter  = task.goCmuRush(pos.getOtherPos(2), player.toBallDir, _, AFTER_KICK_FLAG),
	--Goalie   = task.zgoalie(),
	match = "[L][RA]"
},
["Holding"] = {
	switch = function()
		freeKickDebug()
		if bufcnt(player.toTargetDist("Receiver")<150, HOLDING_CNT+40) then
			return "FixPass"
		end
	end,
	-- Leader   = task.slowGetBall(PASS_POS, flag.dribble, false),
	Leader   = task.staticGetBall(PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(PASS_POS, player.player.toTheirGoalDir),
	Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG),
	--Goalie   = task.zgoalie(),
	match = "{LR}[A]"
},
["FixPass"] = {
	switch = function()
		freeKickDebug()
		-- getBestreceiver()
		-- New_Pass_Pos = player.pos("Receiver")
		-- PASS_POS = CGeoPoint:new_local(1000, 1000)
		if bufcnt(player.kickBall("Leader"), 1, 150) then
			TimeNotUsed, FIX_CNT = cp.toTargetTime(PASS_POS)
			if FIX_CNT <= 0 then
				FIX_CNT = 1
			end
			FIX_CNT = BACK_KICK and FIX_CNT * 0.4 or MIDDLE_KICK and FIX_CNT * 0.75 or FIX_CNT
			-- fake_pos = CGeoPoint:new_local(pass_pos:x(), (param.penaltyWidth / 2 + 12) * -dirFlag)
			return "Shoot"
		end
	end,
	Leader   = task.zget(PASS_POS, _, getPassVel(), flag.kick   + flag.dribble + flag.safe),
	Receiver = task.goCmuRush(PASS_POS, player.toBallDir),
	Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG),
	--Goalie   = task.zgoalie(),
	match = "{LR}[A]"
},
["Fix"] = {
	switch = function()
		freeKickDebug()
		if bufcnt(true, FIX_CNT+5) then
			return "Shoot"
		end
		if skillUtils:isInFlyTime() then
			--changeChipReceiver()
			return "ChipPass"
		end
	end,
	Leader   = task.zget(PASS_POS, _, _, flag.kick  + flag.dribble + flag.safe),
	Receiver = task.goCmuRush(PASS_POS, player.toBallDir),
	Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, AFTER_KICK_FLAG),
	--Goalie   = task.zgoalie(),
	match = "{LR}[A]"
},
["ChipPass"] = {
	switch = function()
		freeKickDebug()
		if not skillUtils:isInFlyTime() then
			return "Shoot"
		end
	end,
	Leader   = task.zget(PASS_POS, _, _, flag.kick  + flag.dribble + flag.safe),
	Receiver = task.zattack(_, _, _, flag.kick + flag.safe),
	Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, AFTER_KICK_FLAG),
	--Goalie   = task.zgoalie(),
	match = "{LR}[A]"
},
["Shoot"] = {
	switch = function()
		freeKickDebug()
		if bufcnt(player.kickBall("Receiver"), 1,150) then
		    return "finish" 
		end
	end,
	Leader   = task.zsupport(),
	Receiver = task.zattack(_, _, _, flag.kick + flag.safe),--task.zget(_, _, _, flag.kick + flag.safe),
	Assister = task.zmarking("First"),
	-- Assister = task.goCmuRush(pos.getOtherPos(2), player.toBallDir, _, AFTER_KICK_FLAG),
	--Goalie   = task.zgoalie(),
	match = "{R}[LA]"
},

name = "TestFreeKick_2022TechChallenge_2",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}