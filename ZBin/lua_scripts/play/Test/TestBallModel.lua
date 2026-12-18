local test_pos = {
    CGeoPoint:new_local(2000,2000),
    CGeoPoint:new_local(-2000,2000),
    CGeoPoint:new_local(-2000,-2000),
    CGeoPoint:new_local(2000,-2000),
}


local get_closest_pos = function()
    return function()
        local min_dist = 99999
        local min_pos = nil
        for i = 1, 4 do
            local dist = (ball.pos() - test_pos[i]):mod()
            if dist < min_dist then
                min_dist = dist
                min_pos = test_pos[i]
            end
        end
        return min_pos
    end
end

local KP = 2500

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
        if (bufcnt(player.infraredOn("Kicker"),10) and ball.inOurPenaltyCheck(200)==false and ball.inTheirPenaltyCheck(200)==false and ball.inFieldCheck(200)) or (ball.pos()-get_closest_pos()()):mod() < 500 then
        -- if ball.pos():get_closest_pos()() < 500 then
            return "test"
        end
	end,
    Kicker = task.fetchBall(get_closest_pos(),_,true),
	match = "(K)"
},

["test"] = {
	switch = function()
        if player.kickBall("Kicker") then
        -- if ball.velMod() > 20 then
            return "wait"
        end
	end,
    Kicker = task.zget(get_closest_pos(),_,KP,flag.kick),
	match = "{K}"
},

["wait"] = {
	switch = function()
        if bufcnt(ball.velMod() < 20,10) or bufcnt(true, 500) then
            return "init"
        end
	end,
    Kicker = task.stop(),
	match = "{K}"
},

name = "TestBallModel",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
