local ALONG_X = 1
local ALONG_Y = 2

local LINEUP_MODE = ALONG_X

local function moveTask(num)
    factor = IS_YELLOW and -1 or 1
    local lineup_target = CGeoPoint:new_local(0,0)
    if LINEUP_MODE == ALONG_X then
        lineup_target = CGeoPoint:new_local(300 + 300 * num, -4200*factor)
    else
        lineup_target = CGeoPoint:new_local(5600*factor, 300 + 300 * num)
    end
    return task.goCmuRush(lineup_target, 0, 800 ,flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle+flag.our_ball_placement)
end

gPlayTable.CreatePlay{

firstState = "move",


["move"] = {
    switch = function()

    end,
    a = moveTask(0),
    b = moveTask(1),
    c = moveTask(2),
    d = moveTask(3),
    e = moveTask(4),
    f = moveTask(5),
    g = moveTask(6),
    h = moveTask(7),
    i = moveTask(8),
    j = moveTask(9),
    k = moveTask(10),
    l = moveTask(11),
    m = moveTask(12),
    n = moveTask(13),
    o = moveTask(14),
    p = moveTask(15),
    match = "{abcdefghijklmnop}"
},


name = "TestLineUp",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}