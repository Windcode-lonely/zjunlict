local PLACE_POS = CGeoPoint:new_local(-4000,2000)
local SHOOT_TARGET = CGeoPoint:new_local(-6000, 0)
local TURN_DIR = 0 --math.pi
local function getPassVel()
    local vel = function ()
        if messinew:getCanKickNow() then
            return messinew:getPassVel() * 0.96 --1.1
        end
        if not messinew:getIsFlat() then 
            return messinew:getPassVel() * 0.85
        end
        return messinew:getPassVel() * 0.9 --
    end
    return vel
end

local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
gPlayTable.CreatePlay{

firstState = "fetchBall",
["fetchBall"] = {
    switch = function()
        debugEngine:gui_debug_x(SHOOT_TARGET)
        if bufcnt(ball.toPointDist(PLACE_POS) < 500, 10) then
            return "turn"
        end
    end,
    Kicker = task.fetchBall(PLACE_POS, _, true),
    match = ""
},
["turn"] = {
    switch = function()
        debugEngine:gui_debug_x(SHOOT_TARGET)
        if bufcnt(player.toTargetDist("Kicker") < 50, 500 ,300) then
            return "kick"
        end
    end,
    Kicker = task.goCmuRush(PLACE_POS, TURN_DIR, _, flag.dribbling),
    match = ""
},
["kick"] = {
    switch = function()
        debugEngine:gui_debug_x(SHOOT_TARGET)
        if bufcnt(player.kickBall("Kicker"), 5 ,300) then
            return "fetchBall"
        end
    end,
    Kicker = task.zget(SHOOT_TARGET, _, 6300, flag.kick),
    match = ""
},

name = "TestRegulation",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}
