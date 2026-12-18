local placePos = {
    CGeoPoint:new_local(-3650,0),
    CGeoPoint:new_local(-3650,300),
    CGeoPoint:new_local(-3650,600),
    CGeoPoint:new_local(-3650,750),
    CGeoPoint:new_local(-3650,900),
    CGeoPoint:new_local(-3800,850),
    CGeoPoint:new_local(-4000,850),
}
local i = 1
function ballPos()
    return function()
        return CGeoPoint:new_local(ball.posX(),ball.posY())
    end
end
local getPlacePos = function()
    return function()
        return placePos[i]
    end
end

gPlayTable.CreatePlay{

firstState = "init",
["init"] = {
	switch = function()	
        if ball.inTheirPenaltyCheck(0) then
            return "wait"
        end
        if bufcnt(player.infraredOn("Leader") ,10)  then
            return "move"
        end
	end,
    Leader = task.fetchBall(_,_,true),
	Goalie = task.zgoalie(),
	match = "[L]"
},
["move"] = {
	switch = function()	
        if ball.posX() > 1000 and ball.posY() > -2000 and ball.posY() < 2000 then
            return "shoot"
        end
        if ball.inTheirPenaltyCheck(0) then
            return "wait"
        end
	end,
	Leader = task.fetchBall(CGeoPoint:new_local(1000,1300),_,true),
    Goalie = task.zgoalie(),
	match = "[L]"
},
["wait"] = {
    switch = function() 
        if not ball.inTheirPenaltyCheck(0) then
            return "move"
        end
    end,
    Leader = task.stop(),
    Goalie = task.zgoalie(),
    match = "[L]"
},
["shoot"] = {
	switch = function()
        if player.kickBall("Leader") then
			return "init"
		end
		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
			debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
			return "init"
		end
	end,
	Leader = task.zget(_,_,_,flag.kick,_,1),
    Goalie = task.zgoalie(),
	match = "[L]"
},





name = "TestShootGoalie",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
