-- testPos = {
--     CGeoPoint:new_local(-3000,0),
--     CGeoPoint:new_local(6050,0),
--     CGeoPoint:new_local(3000,0),
--     CGeoPoint:new_local(3000,400),
--     CGeoPoint:new_local(3000,-400)
-- }

-- local selfpass_flag = false

-- gPlayTable.CreatePlay{

-- firstState = "wait",

-- ["wait"] = {
-- 	switch = function()
-- 		if bufcnt((player.pos("Kicker") - ball.pos()):mod() < 8000,10) then
--             return "selfpass"
-- 		end
-- 	end,
--     Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
-- 	match = ""
-- },

-- ["selfpass"] = {
-- 	switch = function()
-- 		if bufcnt(player.toTheirGoalDist("Kicker") < 6000,60) or selfpass_flag == false then
--             return "attack"
-- 		end
-- 	end,
--     Kicker = task.goSelfPass(testPos[3],player.toTheirGoalDir("Kicker")),
-- 	match = ""
-- },

-- ["attack"] = {
-- 	switch = function()
-- 		if bufcnt(ball.toTheirGoalDist() < 2500,60) then
--             return "reset"
-- 		end
-- 	end,
--     Kicker = task.zattack(testPos[2],_,_,flag.kick),
-- 	match = ""
-- },

-- ["reset"] = {
-- 	switch = function()
-- 		if bufcnt(player.toTargetDist("Kicker") < 50,60) then
--             return "wait"
-- 		end
-- 	end,
--     Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
-- 	match = ""
-- },

-- name = "TestSelfPass",
-- applicable ={
-- 	exp = "a",
-- 	a = true
-- },
-- attribute = "attack",
-- timeout = 99999
-- }




	testPos = {
		CGeoPoint:new_local(1000,1400),
		CGeoPoint:new_local(4000,3000),
		CGeoPoint:new_local(2000,3000),
		CGeoPoint:new_local(2800,2400),
		-- CGeoPoint:new_local(-2000,3000),
		CGeoPoint:new_local(3000,-400)
	}

	local selfpass_flag = false

gPlayTable.CreatePlay{

firstState = "init",
-- firstState = "selfpass1",

["init"] = {
	switch = function()
	  -- if player.kickBall('a') then
	  --   return "chase"
	  -- end
		if (ball.pos() - CGeoPoint:new_local(-500,3000)):mod() < 100 then
		  return "selfpass1"
		end
		-- debugEngine:gui_debug_msg(CGeoPoint:new_local(ball.posX()-300,ball.posY()),"runpos",3)
	end,
	-- a = task.zget(CGeoPoint:new_local(-1000,-2000),nil,3800,kickflag.kick),
	-- Kicker = task.goCmuRush(CGeoPoint:new_local(-2000,-3000),player.toBallDir("a"),_,_),
	Kicker = task.fetchBall(CGeoPoint:new_local(-500,3000),_,true),
	-- a = task.goCmuRush(ball.pos()+Utils.Polar2Vector(100,math.pi/2)),
	match = "(K)"
  },


["selfpass1"] = {
	switch = function()
		if bufcnt(player.toPointDist("Kicker",testPos[1]) < 500,10) then
            return "selfpass2"
		end
	end,
    Kicker = task.goSelfPass(testPos[1]),-- task.goSelfPass(IS_YELLOW and testPos[3] or testPos[4]),
	match = "(K)",
},

["selfpass2"] = {
	switch = function()
		if bufcnt(player.toPointDist("Kicker",testPos[2]) < 500,10) then
            return "selfpass1"
		end
	end,
    Kicker = task.goSelfPass(testPos[2]),
	match = "(K)",
},

name = "TestSelfPass",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}

