local mePos = CGeoPoint:new_local(2000, 1200)
local ballPos = mePos + CVector:new_local(130, -200)

gPlayTable.CreatePlay{
    firstState = "init",
    ["init"] = {
        switch = function ()
            if bufcnt((ball.pos()-ballPos):mod() < 200, 180) then
                return "go"
            end
        end,
        Kicker = function ()
            return task.fetchBall(ballPos, _, true)
        end,
        match = ""
    },
    ["go"] = {
        switch = function ()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,-1000),"last_velx:"..velx(),3)
            -- debugEngine:gui_debug_arc(CGeoPoint:new_local(-500,2000),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),CGeoPoint:new_local(-500,2000),3)
            if bufcnt(player.toTargetDist("Kicker")< 100, 10) then
                return "getball"
            end
        end,
        Kicker = task.goCmuRush(mePos, 1.57),
        match = ""
    },
    ["getball"] = {
        switch = function ()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,-1000),"time:"..time(),3)
            -- debugEngine:gui_debug_arc(target(),error,0,360,3)
            -- debugEngine:gui_debug_line(player.pos("Goalie"),target(),3)
            if player.kickBall("Kicker") then
                return "init"
            end
        end,
        Kicker = task.zget(_,_,1000,flag.dribble + flag.safe + flag.rush + flag.kick),
        match = ""
    },



    name = "TestGetNearBall",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}