-- 新写了一个penalty Kick的脚本，整体思想是球员利用自传快速将球带到预备射门点，然后利用zbreak射门
-- 如果守门员过来抢球，立刻挑射射门。
-- 主要是解决之前带球速度过慢导致超时的问题和射门前摇太长易被抢球的问题
-- 如果要启用注意在Other.lua中进行修改，同时在Tacticlist.lua中添加"Ref/PenaltyKick/Ref_PenaltyKickNew"
-- added by Wang Jiaxuan, 2024.4
local defender = 0
local targetPos = CGeoPoint:new_local(param.pitchLength/2,0)
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle
local pushTime =  60
local function chipPos()
    return function()
        return CGeoPoint:new_local(param.pitchLength/2, 0)
    end
end
-- local chippos = chipPos()
local PASS_REMOTE = 700
local PASS_MIDDLE = 600
local PASS_CLOSE  = 400
local fetchPoint = CGeoPoint:new_local(-1000,0)
-- 自传球的力度大小，根据球的位置进行更改

local shootTarget = function()
	if enemy.posY(defender) > 0 then
		return CGeoPoint:new_local(param.pitchLength/2, -800)
	end
	return CGeoPoint:new_local(param.pitchLength/2, 800)
end

function passPow()
    return function()
        if ball.posX() < -500 then
            return PASS_REMOTE
        else
            if ball.posX() < 1500 then
                return PASS_MIDDLE
            else
                return PASS_CLOSE
            end
        end
    end
end

local function enemyclose()
	if enemy.pos(defender):dist(ball.pos()) < 1500 then 
		return true
	else
		return false
	end
end

local function chipPow()
    return cp.toTarget(chipPos())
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
	return player.toBallDir("Kicker")
end

local linePos = function(num)
    return CGeoPoint:new_local(-param.pitchLength/2 - 100, (num - math.floor(num/2)*2-0.5)*2*(-param.pitchWidth / 2 + (num - 1) * 250))
end

local function keeperComeOut()
    -- if enemy.posX(defender) + enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth - 2000 
	-- if enemy.posX(defender) + enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth + 500 
    --     or enemy.pos(defender):dist(ball.pos()) < 2000 then
	if   enemy.pos(defender):dist(ball.pos()) < 2000 and ball.posX()<2800 then
        return true
    else
        return false
    end
	-- if enemy.posX(defender) + enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth 
end

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function ()
        if cond.isNormalStart() then
            defender = skillUtils:getTheirGoalie()
            return "Judge"
        end
    end,
    Kicker   = task.staticGetBall(targetPos, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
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
    match    = "{K}{RAFMCTBSD}"

},

["Selfpass"] = {
	switch = function ()
        if keeperComeOut() then
            return "Chip"
        end
		if enemyclose() then
			return "Chip"
		end
        if ball.posX() > 3500  then
            return "Judge"
        end
        if bufcnt(true,pushTime) then
            return "Judge"
        end
	end,
	-- Kicker   = task.goChaseBall(passPos(200)),
	-- Kicker   = task.zget(passPos(200), _, kp.toTarget(passPos(100)), flag.kick + flag.safe + flag.dribble + flag.rush + flag.min_dss),
	-- Kicker   = task.goCmuRush(backPos(-200), movedir),--original -150
	Kicker   = task.zget(passPos(150), _, passPow(), flag.kick + flag.safe + flag.rush + flag.min_dss),
	-- Kicker   = task.zget(ball.pos, _, _, flag.safe+flag.norush),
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
    match    = "{KRAFMCTBSD}"
},

["Judge"] = {
    switch = function ()
        if keeperComeOut() then
		-- if true then
            return "Chip"
        end
		if enemyclose() then
			return "Chip"
		end
        if ball.posX() > 0  then
            pushTime = 40
        end
        if ball.posX() > 3500  then
            return "PrepareShoot"
        end
        if bufcnt(true,pushTime) then
            return "Selfpass"
        end
	end,
	Kicker   = task.fetchBall(passPos(500),_,true),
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
    match    = "{KRAFMCTBSD}"
},

["Chip"] = {
	switch = function ()
        -- if bufcnt(player.kickBall("Kicker"), 1 ,9999) then
		if bufcnt(player.kickBall("Kicker"), 1 ,1000) then
            -- return "Judge"
			return "Fetchball"
        end
	end,
	Kicker   = task.zget(chipPos(), _, chipPow(), flag.kick + flag.chip + flag.safe + flag.dribble + flag.rush + flag.min_dss),
	-- Kicker   = task.zget(chippos, _, chipPow(), flag.kick + flag.chip + flag.safe + flag.dribble + flag.rush + flag.min_dss),
	-- Kicker   = task.zpass(),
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
    match    = "{KRAFMCTBSD}"
},

-- ["PrepareShoot"] = {
--     switch = function ()
        
--     end,
--     Kicker   = task.zget(CGeoPoint:new_local(param.pitchLength/2, -800), _, kp.full(), flag.safe+flag.norush+flag.kick),
--     Receiver = task.stop(),
-- 	Assister = task.stop(),
-- 	Fronter  = task.stop(),
-- 	Middle   = task.stop(),
-- 	Center   = task.stop(),
-- 	Tier     = task.stop(),
-- 	Breaker  = task.stop(),
-- 	Special  = task.stop(),
-- 	Defender = task.stop(),
-- 	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
--     match    = "{LRAFMCTBSD}"
-- },

["PrepareShoot"] = {
	switch = function ()
        -- if bufcnt(not player.infraredOn("Kicker"), 3, 9999) then
        --     return "PrepareShoot"
        -- end
		-- if enemyclose()  then 
		if keeperComeOut() then
			return "Chip"
		end
		if bufcnt(player.kickBall("Kicker"), 1 ,1000) then 
			return "FetchBall"
		end
	end,
    Kicker   = task.zbreak(shootTarget, kp.full(), _, _, 1),
	-- Kicker   = task.zdrag()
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
    match    = "{KRAFMCTBSD}"
},
["FetchBall"] = {
	switch = function()
		if ball.toPointDist(fetchPoint)<50 then
			return "Prepare"
		end
	end,
	Kicker = task.fetchBall(fetchPoint, 3000, true),
	-- Tier = task.goCmuRush(PassPos[4], 0),
	-- Goalie = task.zgoalie(),
	match = "{K}"
},

name = "Ref_PenaltyKickNew",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}