testPos = {
    CGeoPoint:new_local(-1000,2000),
    CGeoPoint:new_local(1200,-300),
    CGeoPoint:new_local(-2800,1700)
}
passPos = CGeoPoint:new_local(-600,0)
passVel = 4000

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush 
        return f
    end
    return flag
end

gPlayTable.CreatePlay{

    firstState = IS_YELLOW and "inity" or "initb",

    ["inity"] = {
        switch = function()
            -- if bufcnt(ball.toPointDist(testPos[1]) < 200, 10) then
            if bufcnt(true, 1000) then
                return "pass"		
            end
        end,
        Leader = task.fetchBall(testPos[1],_,true),
        -- Leader = task.goCmuRush(testPos[1],player.toBallDir,_,flag.allow_dss),
        Receiver = task.goCmuRush(testPos[2],player.toBallDir,_,flag.allow_dss),
        match = "{LR}"
    },

    ["pass"] = {
        switch = function()
            if bufcnt(player.kickBall("Leader"),1,200) then
                return "receive"
            end
        end,
        Leader = task.zget(passPos, _, passVel, flag.kick+flag.allow_dss),
        match = "{L}"
    },
    
    ["receive"] = {
        switch = function()
            if bufcnt(true, 300) then
                return "inity"
            end
        end,
        Receiver = task.zget(),
        -- Receiver = task.nonzeroInter(),
        match = "{R}"
    },

    ["initb"] = {
        switch = function()
            -- if player.kickBall("Leader") then 
            if bufcnt(ball.velMod()>3000,10) then
            -- if bufcnt(true, 100) then
                return "marking"		
            end
        end,
        Defender = task.goCmuRush(testPos[3],player.toBallDir,_,DSS),
        match = "{D}"
    },

    ["marking"] = {
        switch = function()
            if bufcnt(true, 500) then
                return "initb"
            end
        end,
        -- Defender = task.nonzeroInter(_,_,_,getFlag()),
        Defender = task.zget(),
        match = "{D}"
    },

name = "TestNonzeroInter",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}