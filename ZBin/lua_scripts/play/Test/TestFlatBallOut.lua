-- wang lijie write to test goaliepasspos in messi and try to optimize in messinew
local PassPos  = {
    CGeoPoint:new_local(6000, 0),
    CGeoPoint:new_local(-5700, 0),
    CGeoPoint:new_local(3000, 2000),
    CGeoPoint:new_local(-3500, -2400),
    CGeoPoint:new_local(3900, -2000),

}
local fetchPoint = CGeoPoint:new_local(3700, 2200)

local function goaliePassPos()
    local gPos = function ()
        return messinew:goaliePassPos()
    end
    return gPos 
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if not messinew:getIsFlat() then
            f = f + flag.chip
        end
        if messinew:getCanKick() then
            f = f + flag.kick
        end
        if messinew:getCanKickNow() then
            f = f + flag.force_kick
        end
        return f
    end
    return flag
end

local function getPassVel()
    local vel = function ()
        if messinew:getCanKickNow() then
            return messinew:getPassVel()
        end
        if not messinew:getIsFlat() then 
            return messinew:getPassVel() * 1.2  --0.69
        end

        return messinew:getPassVel() * 1.2  --0.79
    end
    return vel
end

gPlayTable.CreatePlay{      

    firstState = "init",
    ["init"] = {

        switch = function()
            if player.toTargetDist('Goalie') < 100 and player.toTargetDist('Tier') < 100 then
                return "fetch"
            end
        end,
        Kicker = task.goCmuRush(PassPos[3], -2.5),
        Tier = task.goCmuRush(PassPos[4], -3.5),
        Goalie = task.task.goCmuRush(PassPos[2], 0),

        match = "{KTG}"
    },

    ["fetch"] = {

        switch = function()
            if ball.toPointDist(PassPos[2])<100 then
                return "GoalieFlat"
            end
        end,
        Kicker = task.goCmuRush(PassPos[3], -2.5),
        Tier = task.goCmuRush(PassPos[4], -3.5),
        Goalie = task.fetchBall(PassPos[2], 3000, true),

        match = "{KTG}"
    },

    ["GoalieFlat"] = {

        switch = function()
            if player.kickBall('Goalie') then
                return "BackFlat"
            end
        end,
        Kicker = task.goCmuRush(PassPos[3], -3),
        Tier = task.goCmuRush(PassPos[4], -4.2),
        Goalie = task.zget(PassPos[4],_,_,flag.kick,_, 0.5),

        match = "{KTG}"
    },

    ["BackFlat"] = {
        switch = function()
            if player.kickBall('Tier') then
                return "KickerShoot"
            end   
        end,
        Kicker = task.goCmuRush(PassPos[3], -3),
        Tier = task.zget(PassPos[3],_,_,flag.kick,_, 0.5),
        Goalie = task.zgoalie(),
        match = "{KTG}"
    },
    
    
    ["KickerShoot"] = {
        switch = function()
            if bufcnt(ball.posX()>5000, 5) then
                return "BackPass"
            end
        end,
        Kicker = task.zattack(_, _, getPassVel(), getFlag(), 0.5),
        Tier = task.goCmuRush(PassPos[4], 0),
        Goalie = task.zgoalie(),
        match = "{KTG}"
    },
    
    ["BackPass"] = {
        switch = function()
            if ball.posX() > 4200 and ball.posX()<6000 and ball.posY()<1800 and ball.posY()>-1800 then
                return "FetchBall"
            else
                if player.kickBall('Kicker') then
                    return "GoalieFlat"
                end
            end
        end,
        Kicker = task.zget(PassPos[2],_,_,flag.kick,_, 0.5),
        Tier = task.goCmuRush(PassPos[4], 0),
        Goalie = task.zgoalie(),
        match = "{KTG}"
    },

    ["FetchBall"] = {
        switch = function()
            if ball.toPointDist(fetchPoint)<50 then
                return "BackPass"
            end
        end,
        Kicker = task.fetchBall(fetchPoint, 3000, true),
        Tier = task.goCmuRush(PassPos[4], 0),
        Goalie = task.zgoalie(),
        match = "{KTG}"
    },
    name = "TestFlatBallOut",
    applicable ={
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
}