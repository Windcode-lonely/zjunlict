function getSideChipPos(i)
	local CPos = function ()
		return messinew:getSideChipPos(i)
	end
	return CPos
end
local fetchPoint = CGeoPoint:new_local(3700, 2200)
local initPoint = CGeoPoint:new_local(4500, 4000)
local shootPoint = CGeoPoint:new_local(6000, 0)
local num = 3
gPlayTable.CreatePlay{      

    firstState = "fetch",

    ["fetch"] = {

        switch = function()
            if ball.toPointDist(initPoint)<100 then
                return "Chip"
            end
        end,
        Kicker = task.goCmuRush(getSideChipPos(num), -2.5),
        Tier = task.fetchBall(initPoint, 1000, true),

        match = "{KT}"
    },

    ["Chip"] = {

        switch = function()
            if player.kickBall('Tier') then
                return "Shoot"
            end
        end,
        Kicker = task.goCmuRush(getSideChipPos(num), -2.5),
        Tier = task.zget(getSideChipPos(num),_,3000,flag.chip + flag.kick,_, 0.5),

        match = "{KT}"
    },

    ["Shoot"] = {
        switch = function()
            if player.kickBall('Kicker')  then
                return "fetch"
            end   
        end,
        Kicker = task.zget(shootPoint,_,6300,flag.kick,_, 0.5),
        Tier = task.goCmuRush(initPoint, -4.2),
        match = "{KT}"
    },
    
    name = "TestChip",
    applicable ={
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
}