local defender = 0
local targetPos = CGeoPoint:new_local(4800,0)
-- local dribbleX
-- local dribbleY

theirGoalieNum = skillUtils:getTheirGoalie()

-- function theirGoalieNum()
--     return function()
--         return skillUtils:getTheirGoalie()
--     end
-- end


function chipPos()
    return function()
        return CGeoPoint:new_local(3500, ball.posY() * 1000 / (4500 - ball.posX()))
        -- return CGeoPoint:new_local(3600, ball.posY())
    end
end

function chipPow()
    return function()
        if ball.posX() < 0 then
            return 4500
        else
            return 4500 - 1.5 * ball.posX()
        end
        -- return CGeoPoint:new_local(3600, ball.posY())
    end
end

function ballPos()
    return function()
        return CGeoPoint:new_local(ball.posX(), ball.posY())
    end
end

-- function dribblePos()
--     return function()
--         posX = math.max(math.min(player.posX("Leader") + 200, 2500), player.posX("Leader"))
--         return CGeoPoint:new_local(posX, ball.posY())
--     end
-- end

function passPos()
    return function()
        -- return CGeoPoint:new_local(ball.posX() + 100, ball.posY())
        if enemy.posX(defender) > ball.posX() and enemy.pos(defender):dist(ball.pos()) < 1500 and
            math.abs(enemy.posY(defender) - ball.posY()) < 200 and enemy.isGoalie(defender) == false then
                if enemy.posY(defender) <= ball.posY() then
                    return CGeoPoint:new_local(ball.posX() + 10, ball.posY() + 100)
                else
                    return CGeoPoint:new_local(ball.posX() + 10, ball.posY() - 100)
                end
        else
            if enemy.posX(defender) > ball.posX() and enemy.pos(defender):dist(ball.pos()) < 3000 and
            math.abs(enemy.posY(defender) - ball.posY()) < 200 and enemy.isGoalie(defender) == false then
                if enemy.posY(defender) <= ball.posY() then
                    return CGeoPoint:new_local(ball.posX() + 60, ball.posY() + 100)
                else
                    return CGeoPoint:new_local(ball.posX() + 60, ball.posY() - 100)
                end
            else
                return CGeoPoint:new_local(ball.posX() + 100, ball.posY())
            end
        end
    end
end

local function getAntiKickPos()
    local targetPos = CGeoPoint:new_local(param.pitchLength/2,param.penaltyWidth/2)
    return targetPos
end 

function passPow()
    return function()
        if ball.posX() < -500 then
            return 2500
        else
            if ball.posX() < 1500 then
                return 2100
            else
                return 1800
            end
        end
    end
end

local RunPos = {
    CGeoPoint:new_local(3500,0),
    CGeoPoint:new_local(param.pitchLength/2 - param.penaltyDepth,0),
    CGeoPoint:new_local(3000,-1000)
}

gPlayTable.CreatePlay{

firstState = "goto1",

["goto1"] = {
    switch = function ()
        if cond.isNormalStart() then
            -- return "selfpass"
            return "selfpass"
        end
    end,

    Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth - 400,0),0,_,flag.allow_dss + flag.dodge_ball + flag.our_ball_placement),
    match = ""

},

["selfpass"] = {
	switch = function ()
        -- if enemy.pos(defender):dist(ball.pos()) < 1500 then
        -- print(enemy.velMod(defender) , math.cos(enemy.velDir(defender)))
        -- if enemy.posX(defender)  - enemy.velMod(defender) * math.cos(enemy.velDir(defender)) * 0.5 < 2000 then
        --     return "chip"
        -- end
        -- print(defender)
        -- print(enemy.pos(defender):dist(ball.pos()), math.abs(Utils.Normalize(enemy.dir(defender))) - math.pi * 2 / 3)
        if ball.posX() > 3500  then
            return "shoot_getball"
        end
        if enemy.posX(skillUtils:getTheirGoalie()) < param.pitchLength/2 - param.penaltyDepth then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1000),string.format("enemy.posX(defender):%.2f",skillUtils:getTheirGoalie()))
            return "Chip_shoot"
        end
		-- if bufcnt(player.kickBall("Leader"), 1 ,9999) then
  --           return "rush"
  --       end
        -- debugEngine:gui_debug_x(passPos()(),5)
	end,
	-- Leader   = task.zget(passPos(), _, passPow(), flag.kick + flag.safe + flag.rush + flag.min_dss),

    Goalie   = task.zattack(RunPos[1], _, passPow(), flag.kick + flag.safe + flag.rush + flag.min_dss),
    match = ""
},

["Chip_shoot"] = {
    switch = function ()
        return "Chip_shoot"
    end,
    Goalie   = task.zget(RunPos[2], _, _, flag.chip + flag.kick),
    match = ""
},

["shoot_getball"] = {
    switch = function ()
        if bufcnt(player.infraredOn("Goalie"), 3, 9999) then
            return "shoot"
        end
    end,
    -- Leader   = task.zget(targetPos, _, 6300, flag.kick + flag.safe + flag.dribble + flag.rush + flag.min_dss),
    -- Leader   = task.zget(ballPos(), _, _, flag.safe + flag.rush + flag.min_dss),

    -- Goalie   = task.zget(ballPos(), _, _, flag.safe + flag.rush + flag.min_dss),
    Goalie   = task.zbreak(targetPos, _, _, _, 1),
    match = ""
},


["shoot"] = {
	switch = function ()
        if bufcnt(not player.infraredOn("Goalie"), 3, 9999) then
            return "shoot_getball"
        end
	end,
	-- Leader   = task.zget(targetPos, _, 6300, flag.kick + flag.safe + flag.dribble + flag.rush + flag.min_dss),
    -- Leader   = task.zbreak(targetPos, _, _, _, 1),

    Goalie   = task.zget(_, _, _, flag.kick + flag.safe + flag.rush + flag.min_dss),

    -- Goalie = task.zbreak(targetPos,_,_,_,1),
    -- Goalie   = task.zget(ballPos(), _, _, flag.safe + flag.rush + flag.min_dss),
    match = ""
},

name = "Ref_Big_PenaltyKick_8V8",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
