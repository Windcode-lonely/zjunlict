local defender = 0
local targetPos = CGeoPoint:new_local(param.pitchLength/2-param.penaltyDepth, enemy.posY(defender) and -2000 or 2000)
local zgetPos = CGeoPoint:new_local(0, enemy.posY(defender) and -0 or 0)
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle
local pushTime = 60
local function chipPos()
    return function()
        return CGeoPoint:new_local(param.pitchLength/2, 0)
    end
end

local shootTarget = function()
	return messinew:getShootTarget()
end

local function chipPow()
    return cp.toTarget(chipPos(), 0.90)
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
    return CGeoPoint:new_local(-param.pitchLength/4, (num - math.floor(num/2)*2-0.5)*2*(-param.pitchWidth / 2 + (num - 1) * 250))
end

local function keeperComeOut()
    if (enemy.posX(defender) + enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth + 1000  
        or enemy.pos(defender):dist(ball.pos()) < 2000)  then  
        return true
    else
        return false
    end
end
local function keeperClose()
    if (enemy.pos(defender):dist(ball.pos()) < 2500)  then  
        return true
    else
        return false
    end
end

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function ()
        if cond.isNormalStart() then
            defender = skillUtils:getTheirGoalie()
            return "selfpass"
        end
    end,
    Leader   = task.staticGetBall(zgetPos, false , flag.free_kick + flag.allow_dss + flag.our_ball_placement),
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

["selfpass"] = {
	switch = function ()
		debugEngine:gui_debug_msg(CGeoPoint:new_local(0,3000), enemy.velMod(defender) * math.cos(enemy.velDir(defender)))
		if player.kickBall("Leader") then
			if keeperComeOut() then
				return "Out"
			end
			return "Judge"
		end
	end,
	Leader   = task.zget(zgetPos, _,1740, flag.dribble + flag.safe + flag.rush + flag.kick),
	-- Leader   = task.zattackNew(zgetPos, _,100,  flag.dribble + flag.safe + flag.rush+flag.kick),
	-- Leader = task.goSelfPass(zgetPos, 0, 0),
	-- Leader = task.zpenaltyKick(),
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
        if keeperComeOut() and keeperClose() then
            return "Chip"
		elseif keeperComeOut() and  not keeperClose() then
			return "Out"
		end
        if ball.posX() > 1600  then
            return "PrepareShoot"
        end
	end,
	--Leader   = task.fetchBall(passPos(500),_,true),
	-- Leader = task.zget(CGeoPoint:new_local(2000, 600), _,500, flag.dribble + flag.safe + flag.rush),
	Leader = task.zget(zgetPos, _,1740, flag.dribble + flag.safe + flag.rush + flag.kick),
	-- Leader = task.goSelfPass(targetPos, 0, 0),
	-- Leader = task.zpenaltyKick(),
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

["Out"] = {
    switch = function ()
        if keeperComeOut() and keeperClose() then
            return "Chip"
		end
		if ball.posX() > 1600  then
            return "PrepareShoot"
        end
	end,
	--Leader   = task.fetchBall(passPos(500),_,true),
	-- Leader = task.zget(CGeoPoint:new_local(2000, 600), _,500, flag.dribble + flag.safe + flag.rush),
	Leader = task.zget(targetPos, _,1800, flag.dribble + flag.safe + flag.rush + flag.kick),
	-- Leader = task.goSelfPass(targetPos, 0, 0),
	-- Leader = task.zpenaltyKick(),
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
        if bufcnt(player.kickBall("Leader"), 1 ,9999) then
            return "Judge"
        end
	end,
	Leader   = task.zget(chipPos(), _, chipPow(), flag.kick + flag.chip + flag.safe + flag.dribble + flag.rush + flag.min_dss),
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
	Leader   = task.zget(shootTarget,_, 6300, flag.kick), --task.zbreak(shootTarget, 5500, _, _, 1),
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

name = "Ref_PenaltyKick",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}