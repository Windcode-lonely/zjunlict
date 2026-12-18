local mePos = CGeoPoint:new_local(3500, -300)
local targetPos = CGeoPoint:new_local(6000, -700)

local vel = CGetSettings("Shoot/FlatKickMax","Int")

gPlayTable.CreatePlay{
    firstState = "init",
    -- firstState = "zbreak",
    ["init"] = {
        switch = function ()
            if bufcnt((ball.pos()-mePos):mod() < 200, 180) then
                -- return "getball"
                return "zbreak"
            end
        end,
        Kicker = function ()
            return task.fetchBall(mePos, _, true)
        end,
        match = ""
    },
    ["getball"] = {
        switch = function ()
            if player.kickBall("Kicker") then
                return "init"
            end
        end,
        Kicker = task.zget(targetPos,_, vel, flag.dribble + flag.kick),
        match = ""
    },
    ["zbreak"] = {
        switch = function ()
            if player.kickBall("Kicker") then
                return "init"
            end
        end,
        Kicker = task.zbreak(targetPos,vel,false,_,_),
        match = ""
    },



    name = "TestShoot",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}