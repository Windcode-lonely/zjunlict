-- wang lijie write to test goaliepasspos in messi and try to optimize in messinew
local PassPos  = {
    CGeoPoint:new_local(6000, 0),
    CGeoPoint:new_local(-6000, 0),
    CGeoPoint:new_local(3000, 2000),
}
local fetchPoint = CGeoPoint:new_local(3700, 2200)

local function goaliePassPos()
    local gPos = function ()
        return messi:goaliePassPos()
    end
    return gPos 
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if messi:needChip() then
            f = f + flag.chip
        end
        if messi:needKick() then
            f = f + flag.kick
        end
        if messi:kickNow() then
            f = f + flag.force_kick
        end
        return f
    end
    return flag
end

local function getPassVel()
    local vel = function ()
        if messi:kickNow() then
            return messi:passVel()
        end
        if messi:needChip() then 
            return messi:passVel() * 1.2  --0.69
        end

        return messi:passVel() * 1.2  --0.79
    end
    return vel
end

gPlayTable.CreatePlay{      
    firstState = "BackPass",
    ["GoaliePass"] = {

        --messinew:showDebug(),
        --debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), goaliePassPos()),
        switch = function()
            if player.kickBall('Goalie') then
                return "LeaderShoot"
            end
        end,
        Leader = task.goCmuRush(PassPos[3], 0),
        Goalie = task.zgoalie(goaliePassPos()),
        match = "{LG}"
    },
    
    ["LeaderShoot"] = {
        switch = function()
            if bufcnt(ball.posX()>5000, 5) then
                return "BackPass"
            end
        end,
        Leader = task.zattack(_, _, getPassVel(), getFlag(), 0.5),
        Goalie = task.zgoalie(),
        match = "{LG}"
    },
    
    ["BackPass"] = {
        switch = function()
            if ball.posX() > 4200 and ball.posX()<6000 and ball.posY()<1800 and ball.posY()>-1800 then
                return "FetchBall"
            else
                if player.kickBall('Leader') then
                    return "GoaliePass"
                end
            end
        end,
        Leader = task.zget(PassPos[2],_,_,flag.kick,_, 0.5),
        Goalie = task.zgoalie(),
        match = "{LG}"
    },

    ["FetchBall"] = {
        switch = function()
            if ball.toPointDist(fetchPoint)<50 then
                return "BackPass"
            end
        end,
        Leader = task.fetchBall(fetchPoint, 3000, true),
        Goalie = task.zgoalie(),
        match = "{LG}"
    },
    name = "TestGoaliePassPos",
    applicable ={
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
}