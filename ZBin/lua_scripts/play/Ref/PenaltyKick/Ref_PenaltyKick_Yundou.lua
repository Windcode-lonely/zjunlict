local defender = 0
local targetPos = CGeoPoint:new_local(param.pitchLength/2, 600)
local zgetPos = CGeoPoint:new_local(3000, -1000)
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle
local pushTime = 60
local function chipPos()
    return function()
        -- if enemy.posY(defender) > param.goalWidth / 6 then
		-- 	return CGeoPoint:new_local(param.pitchLength/2, -param.goalWidth / 4)
		-- elseif enemy.posY(defender) < -param.goalWidth / 6 then
		--  	return CGeoPoint:new_local(param.pitchLength/2, param.goalWidth / 4)
		-- else
			return CGeoPoint:new_local(param.pitchLength/2, 0)
		-- end
    end
end
local dribblePower = 1200
local enemyvel = 2000
local shootTarget = function()
	return function()
		-- return CGeoPoint:new_local(ball.posX() + dx, ball.posY())
		if enemy.posY(defender) > param.goalWidth / 10 then
			return CGeoPoint:new_local(param.pitchLength/2, -750)
		elseif enemy.posY(defender) < -param.goalWidth / 10 then
		 	return CGeoPoint:new_local(param.pitchLength/2, 750)
		else
			return CGeoPoint:new_local(param.pitchLength/2, -750)
		end
	end
	--  return messinew:getShootTarget()
end

local chipTimePredict = function()
	return cp.toTargetTime(CGeoPoint:new_local(param.pitchLength / 2, 0)) / param.frameRate * enemyvel
end

local function chipPow()
    return cp.toTarget(chipPos(), 0.9)
end

local function passPos(dx)
	
	return function()
		-- return CGeoPoint:new_local(ball.posX() + dx, ball.posY())
		if enemy.posY(defender) <= ball.posY() then
			return CGeoPoint:new_local(ball.posX() + dx, math.min(ball.posY() + 10, param.penaltyWidth/4.0))
		else
			return CGeoPoint:new_local(ball.posX() + dx, math.max(ball.posY() - 10, -param.penaltyWidth/4.0))
		end
	end
end

local function backPos(dx)
	return function()
		return CGeoPoint:new_local(ball.posX() + dx, ball.posY())
	end
end

local movedir = function()
	return player.toBallDir("Leader")
end

local linePos = function(num)
    return CGeoPoint:new_local(-param.pitchLength/2 + 200, (num - math.floor(num/2)*2-0.5)*2*(-param.pitchWidth / 3 + (num - 1) * 250))
end

local function keeperComeOut()
	debugEngine:gui_debug_msg(CGeoPoint:new_local(0,3200), enemy.posX(defender) - enemy.velMod(defender) * math.cos(enemy.velDir(defender)))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(0,3400), param.pitchLength / 2 - param.penaltyDepth + 500 - chipTimePredict())
	debugEngine:gui_debug_msg(CGeoPoint:new_local(0,3600), enemy.pos(defender):dist(ball.pos()))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(0,3800), enemy.posX(defender))
    if (enemy.posX(defender) - enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth + 500 - chipTimePredict()
        or enemy.pos(defender):dist(ball.pos()) < 3000)
		or enemy.posX(defender) < 2750  then  
        return true
    else
        return false
    end
end

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function ()
		debugEngine:gui_debug_msg(CGeoPoint(4000, 3500), string.format("chip Time: %f", chipTimePredict()), 3)
        if cond.isNormalStart() then
            defender = skillUtils:getTheirGoalie()
            return "zget"
        end
    end,
    Leader   = task.staticGetBall(CGeoPoint:new_local(3000, -1500), false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(linePos(1), 0, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), 0, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), 0, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), 0, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), 0, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), 0, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), 0, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), 0, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), 0, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{L}{RAFMCTBSD}"
},

["zget"] = {
	switch = function ()
		debugEngine:gui_debug_msg(CGeoPoint(4000, 3500), string.format("chip Time: %f", chipTimePredict()), 3)
		debugEngine:gui_debug_msg(CGeoPoint:new_local(0,3000), enemy.velMod(defender) * math.cos(enemy.velDir(defender)))
		if player.kickBall("Leader") then
			if keeperComeOut() then
				return "Chip"
			end
			return "Judge"
		end
	end,
	Leader   = task.zget(CGeoPoint:new_local(2500, -2500), _,10, flag.force_kick+ flag.kick), --task.goSelfPass(zgetPos),
	Receiver = task.goCmuRush(linePos(1), 0, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), 0, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), 0, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), 0, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), 0, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), 0, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), 0, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), 0, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), 0, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
	match    = "{L}{RAFMCTBSD}"
},


["Judge"] = {
    switch = function ()
		debugEngine:gui_debug_msg(CGeoPoint(4000, 3500), string.format("chip Time: %f", chipTimePredict()), 3)
        if keeperComeOut() and player.toPointDist("Leader", CGeoPoint:new_local(3000, -1000)) > 2000 then
            return "Chip"
        end
        if ball.posX() > 3000  then
            return "PrepareShoot"
        end
	end,
	--Leader   = task.fetchBall(passPos(500),_,true),
	Leader = task.zget(CGeoPoint:new_local(4000, -1000), _,1200, flag.kick), --task.goSelfPass(zgetPos),   
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

["Chip"] = {
	switch = function ()
		debugEngine:gui_debug_msg(CGeoPoint(4000, 3500), string.format("chip Time: %f", chipTimePredict()), 3)
        if bufcnt(player.kickBall("Leader"), 1 ,9999) then
            return "Judge"
        end
	end,
	Leader   = task.zget(chipPos(), _, chipPow(), flag.kick + flag.chip + flag.safe + flag.dribble + flag.rush + flag.min_dss, _, 0.5),
    Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

["PrepareShoot"] = {
	switch = function ()
	end,
    Leader   = task.zget(shootTarget(),_, 6300, flag.kick),-- task.zbreak(shootTarget, 6300, _, _, 1),
    Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

name = "Ref_PenaltyKick_Yundou",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
