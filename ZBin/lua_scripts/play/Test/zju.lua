local ZPos  = {
    CVector:new_local(1600,1200),
    CVector:new_local(1600,0),
    CVector:new_local(1600,-1200),
    CVector:new_local(600,-600),
    CVector:new_local(-533,533),
    CVector:new_local(-1600,1200),
    CVector:new_local(-1600,0),
    CVector:new_local(-1600,-1200)
}

local JPos  = {
    CVector:new_local(1600,-1000),
    CVector:new_local(800,-1000),
    CVector:new_local(0,-1000),
    CVector:new_local(-800,-1000),
    CVector:new_local(-1600,-1000),
    CVector:new_local(-2200,0),
    CVector:new_local(-1600,1000),
    CVector:new_local(-800,1000)
}

local UPos  = {
    CVector:new_local(1000,-1500),
    CVector:new_local(0,-1500),
    CVector:new_local(-1000,-1300),
    CVector:new_local(-2000,-500),
    CVector:new_local(-2000,500),
    CVector:new_local(-1000,1300),
    CVector:new_local(0,1500),
    CVector:new_local(1000,1500)
}

local HPos = {
    CVector:new_local(2000,1200),
    CVector:new_local(0,1200),
    CVector:new_local(-2000,1200),
    CVector:new_local(0,400),
    CVector:new_local(0,-400),
    CVector:new_local(2000,-1200),
    CVector:new_local(0,-1200),
    CVector:new_local(-2000,-1200)
}

local letters = {
    ["Z"] = ZPos,
    ["J"] = JPos,
    ["U"] = UPos,
    ["H"] = HPos
}

local center = CGeoPoint:new_local(2000,0)
local scale = 0.7-- local angle = 0
local angle = math.pi/2
local delay = 300
local letterOrder = {"Z", "J", "U"}
-- local letterOrder = {"H", "Z"}
local letterIndex = 1

local getTask = function(index)
    return function()
        local pos = center + letters[letterOrder[letterIndex]][index]:rotate(angle) * scale
        return task.goCmuRush(pos, _, _, flag.allow_dss + flag.our_ball_placement)
    end
end

gPlayTable.CreatePlay{

firstState = "show",

switch = function()
    if bufcnt(true, delay) then
        letterIndex = letterIndex + 1
        if letterIndex > #letterOrder then
            letterIndex = 1
        end
        return "show"
    end
    debugEngine:gui_debug_msg(center, letterOrder[letterIndex])
end,

["show"] = {
    a = getTask(1),
    b = getTask(2),
    c = getTask(3),
    d = getTask(4),
    e = getTask(5),
    f = getTask(6),
    g = getTask(7),
    h = getTask(8),
    match = "(abcdefgh)"
},

name = "zju",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}