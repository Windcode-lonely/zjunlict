local exist_nums = {}
local kicker_number = 0
local inter_number = 1
local inter_start_cycle = 0

local KICK_POS = CGeoPoint:new_local(3500, -1000)
local INTER_WAIT_POS = CGeoPoint:new_local(-3500, -1000)
local KICK_TARGET = CGeoPoint:new_local(-3500, -3500)

local KICK_POWER = 4500
local KICK_FLAG = flag.dribble + flag.safe + flag.rush + flag.kick
local MOVE_FLAG = flag.dodge_ball + flag.our_ball_placement + flag.allow_dss
local DRIBBLE_FLAG = flag.dribbling + flag.allow_dss

local FETCH_BALL = 1
local WAIT_KICK = 2
local GOTO_POS = 3
local ONLY_GETBALL = 4
local kicker_state = FETCH_BALL

local get_kicker_num = function()
	return kicker_number
end

local get_inter_num = function()
	return inter_number
end

local kick_dir = function()
	return (KICK_TARGET - KICK_POS):dir()
end

local inter_wait_dir = function()
	return (ball.pos() - player.pos(inter_number)):dir()
end

local init = function()
	exist_nums = {}
	for i = 0, param.maxPlayer - 1 do
		if player.valid(i) then
			table.insert(exist_nums, i)
		end
	end
	if table.getn(exist_nums) < 2 then
		print("Error : TestGetballIntercept needs at least two valid robots.")
		kicker_number = -1
		inter_number = -1
		return
	end
	kicker_number = exist_nums[1]
	inter_number = exist_nums[2]
	kicker_state = FETCH_BALL
end

local swap_roles = function()
	local tmp = kicker_number
	kicker_number = inter_number
	inter_number = tmp
	kicker_state = FETCH_BALL
end

local show_debug = function(state_msg)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(-4200, 1600), "GetBall INTER " .. state_msg, 3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(-4200, 1400), string.format("kicker:%d inter:%d", kicker_number, inter_number), 3)
	-- debugEngine:gui_debug_msg(CGeoPoint:new_local(-4200, 1200), string.format("kicker_state:%d", kicker_state), 3)
	debugEngine:gui_debug_x(KICK_POS, 3)
	debugEngine:gui_debug_x(INTER_WAIT_POS, 4)
	debugEngine:gui_debug_line(KICK_POS, KICK_TARGET, 3)
end

local inter_finished = function()
	return player.kickBall(inter_number)
		or player.infraredCount(inter_number) > 8
		or (player.toBallDist(inter_number) < 120 and ball.velMod() < 500)
		or not ball.inFieldCheck(0)
		or vision:getCycle() - inter_start_cycle > 180
end

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
		init()
		return "prepare"
	end,
	match = ""
},

["prepare"] = {
	switch = function()
		show_debug("prepare")
		local inter_pos_ready = player.pos(inter_number):dist(INTER_WAIT_POS) < 180
		local kicker_pos_ready = ball.pos():dist(KICK_POS) < 100
		local can_kick = inter_pos_ready and kicker_pos_ready
		-- debugEngine:gui_debug_msg(CGeoPoint:new_local(-4200, 1200), string.format("inter_ready:%s", tostring(inter_pos_ready)), 3)
		-- debugEngine:gui_debug_msg(CGeoPoint:new_local(-4200, 1000), string.format("kicker_ready:%s", tostring(kicker_pos_ready)), 3)
		if bufcnt(can_kick, 20, 5000) then
			return "kick"
		end
	end,
	[get_kicker_num] = function()
		return task.fetchBall(KICK_POS, _, true)
	end,
	[get_inter_num] = task.goCmuRush(INTER_WAIT_POS, inter_wait_dir, _, MOVE_FLAG),
	match = ""
},

["kick"] = {
	switch = function()
		show_debug("kick")
		if player.kickBall(kicker_number) then
			inter_start_cycle = vision:getCycle()
			return "intercept"
		end
	end,
	[get_kicker_num] = task.zget(KICK_TARGET, _, KICK_POWER, KICK_FLAG),
	[get_inter_num] = task.goCmuRush(INTER_WAIT_POS, inter_wait_dir, _, MOVE_FLAG),
	match = ""
},

["intercept"] = {
	switch = function()
		show_debug("intercept")
		if bufcnt(inter_finished(), 1, 180) then
			swap_roles()
			return "prepare"
		end
	end,
	[get_kicker_num] = task.stop(),
	[get_inter_num] = task.zget(_, _, KICK_POWER, KICK_FLAG),
	match = ""
},

name = "TestInterceptPredict",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}