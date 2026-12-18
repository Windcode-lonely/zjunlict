local sPos = ball.antiYPos(CGeoPoint:new_local(3200,1300))
local pPos = pos.passForTouch(sPos)
local fPos = {
	ball.antiYPos(CGeoPoint:new_local(3000,0)),
	-- ball.antiYPos(CGeoPoint:new_local(-500,2400)) -- [1]
	ball.antiYPos(CGeoPoint:new_local(1200,-2900)) -- [2]

}

local pass_pos = messi:freeKickPos();

local PASS_POS = function ()
	return pass_pos
end
local Goalpos = CGeoPoint(param.pitchLength/2,0)

local StartPos = function()
	local x = math.random(param.pitchLength/2.0-1000,param.pitchLength/2.0-100)
	local y = math.random()
	if y > 0.5 then
		y = math.random(param.pitchWidth / 2.0-1000,param.pitchWidth / 2.0-250)
	else
		y = -math.random(param.pitchWidth / 2.0-1000,param.pitchWidth / 2.0-250)
	end
	return CGeoPoint:new_local(x, y)
end

local ZJUPOS = StartPos()
local function fetchPos()
	return ZJUPOS
end

function closestenemydist(point)
	return function()
		local enemydist = enemy.nearestToPointdist(point)
		return enemydist
	end
end

function enemyincircle(point,dist)
	return function()
		local number = enemy.numberinCircle(point,dist)
		return number
	end
end

function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel() * 0.8
        end

        return messi:passVel() * 0.8
    end
    return vel
end

gPlayTable.CreatePlay{

firstState = "init",
["init"] = {
	switch = function()
		pass_pos = messi:freeKickPos()
		debugEngine:gui_debug_msg(PASS_POS(), "FREEKICKPOS")     
		if bufcnt(player.toTargetDist("Leader")<200,5) then
			return "goto"
		end
	end,
	Leader = task.staticGetBall(PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.stop(),
	match  = "{LR}"
},

["goto"] = {
	switch = function()
		-- pass_pos = messi:freeKickPos()
		debugEngine:gui_debug_msg(PASS_POS(), "FREEKICKPOS")     
		if bufcnt(player.toTargetDist("Receiver")<200,20) then
			return "wait"
		end
	end,
	Leader = task.staticGetBall(PASS_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
	match  = "{LR}"
},
["wait"] = {  
	switch = function()
		if bufcnt(player.toTargetDist("Receiver")<200,20) then
			if(ball.posX()<player.posX("Receiver"))then 
				return "pass"
			else
				return "directpass"
			end

		end
	end,
	Leader = task.slowGetBall(PASS_POS,false),
	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
	match = "{LR}"
},
["directpass"] = {
	switch = function()
		if player.kickBall("Leader") then
			return "waitforshoot"
		end
	end,
	Leader = task.zfreekick(PASS_POS,nil,nil, flag.kick  + flag.dribble + flag.safe),
	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
	match = "{LR}"
},

["pass"] = {
	switch = function()
		if player.kickBall("Leader") then
			return "waitforshoot"
		end
	end,
	Leader = task.zfreekick(PASS_POS,nil,nil, flag.kick  + flag.dribble + flag.safe),
	Receiver = task.goCmuRush(PASS_POS,player.toBallDir),
	match = "{LR}"
},

["directkick"] = {
	switch = function()
		if player.kickBall("Receiver") then
			-- ZJUPOS = StartPos()
			return "finish"
		end
	end,
	Receiver = task.zfreekick(_, Goalpos, _, flag.kick,_,0.8),
	Leader = task.goCmuRush(PASS_POS,player.toBallDir),
	match  = "{LR}"
},

["waitforshoot"] = {  
	switch = function()
		-- if enemyincircle(PASS_POS(),1100)()>=3 then
		-- 	return "finish"
		if bufcnt(player.toTargetDist("Receiver")<200,10) then
			
				return "kick"

		end
	end,
	Leader = task.stop(),
	Receiver = task.goCmuRush(PASS_POS,player.toBallDir),
	match = "{LR}"
},

["kick"] = {
	switch = function()
		if bufcnt(player.kickBall("Receiver"),5,100) then
			-- ZJUPOS = StartPos()
			return "finish"
		end
	end,
	Receiver = task.zattack(_, _, getPassVel(), flag.kick + flag.safe),
	Leader = task.stop(),
	match  = "{LR}"
},

-- ["reset"] = {
-- 	switch = function()
-- 		if bufcnt(player.toPointDist("Leader", ZJUPOS) < 200, 20) then
-- 			pass_pos = messi:freeKickPos()
-- 			return "goto"
-- 		end
-- 	end,
-- 	Receiver = task.goCmuRush(PASS_POS,player.toTheirGoalDir),
-- 	Leader = task.fetchBall(fetchPos, _, true),
-- 	match  = "{LR}"
-- },

name = "TestFreeKick_2022TechChallenge_3",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
