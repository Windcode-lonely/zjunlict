--[[
    此脚本用于测试快速过禁区角点路径规划
]]

-- local kicker1_number = 0
-- local kicker2_number = 1
-- local kicker_number = kicker1_number
-- local CENTER = CGeoPoint(3800, -1900)
-- local kickerpos1 = CGeoPoint(5000, -3000)
-- local kickerpos2 = CGeoPoint(2600, -800)

-- local get_kicker_num = function()
-- 	return kicker_number
-- end

-- local STATE = 1
-- local FETCH_BALL = 1
-- local WAIT_KICK = 2
-- local GOTO_POS=3
-- local ONLY_GETBALL=4

-- local KICKER_TASK = function()
-- 	target_pos = CENTER
-- 	wait_pos = get_wait_pos(kicker_side, -1)()

-- 	local goto_dir = (target_pos - wait_pos):dir()

-- 	local dist = player.pos(kicker_number):dist(wait_pos)
-- 	local ball_dist = ball.toPointDist(wait_pos)
-- 	local dir_diff = Utils.Normalize(player.dir(kicker_number)-goto_dir)
-- 	local infraredOn = player.infraredCount(kicker_number)
-- 	debugEngine:gui_debug_msg(CGeoPoint(-4000,600),string.format("infraredOn:%.2f",infraredOn),3)

-- 	if ball_dist < 200 and infraredOn<=10 then --防止球在目标点但不在嘴里 fetchball不拿球
-- 		STATE = ONLY_GETBALL
	
-- 	elseif player.kickBall(kicker_number) or infraredOn <= 2 then
-- 		STATE = FETCH_BALL
-- 	elseif infraredOn > 20 and dist < 200 then
-- 		debugEngine:gui_debug_msg(CGeoPoint(-4000,1000),string.format("dirdiff:%.5f",dir_diff),3)
-- 		debugEngine:gui_debug_msg(CGeoPoint(-4000,1200),string.format("rotvel:%.5f",player.rotVel(kicker_number)),3)
-- 		STATE = GOTO_POS
-- 		print("go to pos")
-- 		if dist < 200 then
-- 			print("get pos")
-- 			if bufcnt( math.abs(dir_diff) < math.pi/180*8, 20, 1000) and player.rotVel(kicker_number) < 0.2 then
-- 				print("wait kick")
-- 				STATE = WAIT_KICK
-- 			end
-- 		end
-- 	end
-- 	debugEngine:gui_debug_msg(CGeoPoint(-4000,1400),string.format("state:%d",STATE),3)
-- 	debugEngine:gui_debug_msg(CGeoPoint(-4000,1600),string.format("power:%.2f",power()()),3)
-- 	debugEngine:gui_debug_msg(CGeoPoint(-4000,800),string.format("dist:%.2f",ball.toPointDist(last_pos)),3)
-- 	-- debugEngine:gui_debug_msg(CGeoPoint(-4000,700),string.format("cnt:%d",cnt),3)
-- 	debugEngine:gui_debug_x(last_pos,3)
-- 	if STATE == FETCH_BALL then
-- 		return task.fetchBall(wait_pos,_,true)
-- 	elseif STATE == GOTO_POS then
-- 		return task.goCmuRush(wait_pos,goto_dir,_,flag.dribbling)
-- 	elseif STATE == WAIT_KICK then
-- 		return task.zget(target_pos,_,power(),KICK_FLAG)
-- 	elseif STATE == ONLY_GETBALL then
-- 		-- local only_getball_flag = flag.dribble + flag.rush
-- 		-- if bufcnt( math.abs(dir_diff) < math.pi/180*8, 20, 1000) and player.rotVel(kicker_number) < 0.2 then
-- 		-- 	only_getball_flag = only_getball_flag + KICK_FLAG
-- 		-- end
-- 		-- return task.zget(target_pos,_,power(),only_getball_flag)
-- 		if infraredOn < 10 then
-- 			return task.zget(target_pos)
-- 		else
-- 			return task.goCmuRush(wait_pos,goto_dir,_,flag.dribbling)
-- 		end
-- 	end
-- end


gPlayTable.CreatePlay{

-- firstState = IS_YELLOW and "attack" or "defense",
firstState = "defense",

["defense"] = {
	switch = function()
	end,
	-- Goalie = task.zgoalie(_,1800,flag.kick+flag.chip),
	-- Kicker = LEADER_TASK_ONETEAM,
	-- a = task.siuuuBack(4),
	-- b = task.siuuuBack(4),
	-- c = task.siuuuBack(4),
	-- d = task.siuuuBack(4),
	-- a = task.zback(3, 1),
	-- b = task.zback(3, 2),
	-- c = task.zback(3, 3),
	b = task.siuuuBack(2),
	d = task.siuuuBack(2),
	-- c = task.zmarking("Zero",_,getAttackerNum(0)),
	-- e = task.zmarking("First"),
	-- d = task.zget(),
	match = "{bd}"
	-- match = "{abcd}"
},

-- ["attack"] = {
-- 	switch = function()
-- 	end,
-- 	Kicker = LEADER_TASK,
-- 	match = ""
-- },

name = "TestBack",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999

}