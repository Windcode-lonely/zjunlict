

-- mode: 
local STATIC    = 0
local CHASE      = 1
local INTER_TOUCH = 2
local DRIBBLE   = 3
local zget_mode = INTER_TOUCH

local mode_fixed = true


local get_assister_pos = function()
    return function()
        if zget_mode == STATIC then
            return CGeoPoint:new_local(1600,0)
        elseif zget_mode == CHASE then
            return CGeoPoint:new_local(-3900,-1700)
        elseif zget_mode == INTER_TOUCH then
            -- return CGeoPoint:new_local(3700, 0)
            return CGeoPoint:new_local(3900, 2300)
            -- return CGeoPoint:new_local(3300, 3800)
        elseif zget_mode == DRIBBLE then
            return CGeoPoint:new_local(-2000,-4000)
        end
    end
end

local get_kicker_pos = function()
    return function()
        if zget_mode == STATIC then
            return CGeoPoint:new_local(2000,0)
        elseif zget_mode == CHASE then
            return CGeoPoint:new_local(-4000,0)
        elseif zget_mode == INTER_TOUCH then
            -- return CGeoPoint:new_local(2000,3000)
            return CGeoPoint:new_local(1000,-2100)
        elseif zget_mode == DRIBBLE then
            return CGeoPoint:new_local(-2800,-4100)
        end
    end
end

local get_pass_target = function()
    return function()
        if zget_mode == STATIC then
            return CGeoPoint:new_local(3000,0)
        elseif zget_mode == CHASE then
            return CGeoPoint:new_local(0,0)
        elseif zget_mode == INTER_TOUCH then
            return player.pos("Leader")
            -- return CGeoPoint:new_local(3300, -4100)
        elseif zget_mode == DRIBBLE then
            -- return player.pos("Leader")
            return CGeoPoint:new_local(-2000,0)
        end
    end
end

local get_shoot_target = function()
    if zget_mode == INTER_TOUCH then
        -- return CGeoPoint:new_local(6000,2500)
        return CGeoPoint:new_local(6000,0)
    end
    return CGeoPoint:new_local(-6000,0)
end

local update_mode = function()
    if not mode_fixed then
        zget_mode = zget_mode + 1
        if zget_mode > DRIBBLE then
            zget_mode = STATIC
        end
    end
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush + flag.kick
        -- if messinew:needChip() then
        --     f = f + flag.chip
        -- end
        -- if messinew:getCanKick() then
        --     f = f + flag.kick
        -- end
        -- if zget_mode == INTER_TOUCH and messinew:needChip
        --     f = f + flag.chip
        -- end
        -- if messinew:getCanKickNow() then
        --     f = f + flag.force_kick
        -- end
        return f
    end
    return flag
end

local function getPassVel()
    local vel = function ()
        if zget_mode == STATIC then
            return messinew:getPassVel()
        elseif zget_mode == CHASE then
            return messinew:getPassVel() * 0.95
        elseif zget_mode == INTER_TOUCH then
            return 4700
        elseif zget_mode == DRIBBLE then
            -- return messinew:getPassVel() * 0.8
            return 2700
        end
    end
    return vel
end

local displayMode = function()
    local mode_string = ""
    if zget_mode == STATIC then
        mode_string = "STATIC"
    elseif zget_mode == CHASE then
        mode_string = "CHASE"
    elseif zget_mode == INTER_TOUCH then
        mode_string = "INTER_TOUCH"
    elseif zget_mode == DRIBBLE then
        mode_string = "DRIBBLE"
    end
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1000),"Current Mode:" .. mode_string,3)
end

local use_quick_fetch = false

local quickFetch = function(pos, target)
    return function()
        if not use_quick_fetch then
            return task.fetchBall(target,_,true)
        end
            
        local itarget = target
        local ipos = pos
        if type(target) == "function" then
            itarget = target()
        end
        if type(pos) == "function" then
            ipos = pos()
        end
        if (ball.pos() - itarget):mod() < 2000 or Utils.InTheirPenaltyArea(ball.pos(), 5) then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1200),"fetchBall",3)
            return task.fetchBall(target,_,true)
        else
            local angle = math.atan2(itarget:y() - ipos:y(), itarget:x() - ipos:x())
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1200),"SelfPass",3)
            return task.goSelfPass(target, angle, 0)
        end
    end
end

local ASSISTER_TASK  = function()
    if zget_mode == STATIC then
        return task.goCmuRush(CGeoPoint:new_local(1000,500))
    else
        return task.stop()
    end
end

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
    switch = function()
        displayMode()
        local ball2target = ball.pos() - get_assister_pos()()
        if bufcnt(ball2target:mod() < 300, 100) then
            return "pass"
        end
    end,
    -- Assister = task.fetchBall(get_assister_pos(),_,true),
    Assister = quickFetch(player.pos("Assister"), get_assister_pos()),
    Leader = task.goCmuRush(get_kicker_pos(),math.pi,_,flag.allow_dss+flag.dodge_ball),
    match = "(LA)"
},

["pass"] = {
    switch = function()
        displayMode()
        if player.kickBall("Assister") or zget_mode == STATIC then
            return "shoot"
        end
    end,
    Assister = task.zget(get_pass_target(),_,getPassVel(),getFlag(),_,1),
    Leader = task.goCmuRush(get_kicker_pos(),math.pi,_,flag.allow_dss),
    match = "{LA}"
},

["shoot"] = {
    switch = function()
        displayMode()
        if player.kickBall("Leader") then
            update_mode()
            return "init"
        end
    end,
    -- Assister = task.substitution(),
    Assister = ASSISTER_TASK,
    -- Leader = task.zget(get_shoot_target(),_,_,flag.kick),
    Leader = task.zget(get_shoot_target(),_,1000,getFlag()),
    match = "{LA}"
},


name = "TestZGetNew",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}