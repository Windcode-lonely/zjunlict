local IS_CHIP = CGetSettings("ZAutoFit/chipparamtest","Bool")
-- local IS_SIMULATION = CGetIsSimulation()
local kick_power = 0
local kicker_number = 0
local last_number = 0
local last_pos = CGeoPoint:new_local(0,0)
local kicked = false
local kicker_side = 1
local kick_target = CGeoPoint:new_local(0,0)
local nkick = 0

--chip:30-120 flat: 27-60,60-120
local KICK_FLAG = IS_CHIP and flag.kick + flag.chip or flag.kick
local max_power = IS_CHIP and 85 or 125
local min_power = 25
local low_power_threshold = 25
local currentPower = min_power
local step = IS_CHIP and 5 or 10

local get_kicker_num = function()
	return kicker_number
end

local power = function()
    return function()
    	if not IS_SIMULATION then 
    		currentPower = low_power_threshold + step * nkick
			if IS_CHIP then
				return low_power_threshold + 20 + step * nkick
			elseif currentPower <= max_power then
				currentPower = low_power_threshold + step * nkick
			else
				currentPower = min_power
			end
			return currentPower
    	end	
		return 3000
	end
end

local exist_nums = {}

local append_side = 1
local left_side = {}
local right_side = {}

local left_next_index = 1
local right_next_index = 1


local player_side = {}

local CENTER = IS_CHIP and CGeoPoint:new_local(4500, 0) or CGeoPoint:new_local(2000, -2000)

local OFFSET = IS_CHIP and CVector:new_local(0, 2000) or CVector:new_local(1000, 0)

local ROBOT_OFFSET = IS_CHIP and CVector:new_local(0, 500) or CVector:new_local(500, 0)

local FLAG = flag.dodge_ball + flag.our_ball_placement + flag.allow_dss

local fixPos = function(pos)
	if (pos-ball.pos()):mod() < 200 then
		debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1200),"pos2 changed",3)
		local ball2medir = (pos - ball.pos()):dir()
		return pos + Utils.Polar2Vector(200, Utils.Normalize(ball2medir))
	else
		return pos
	end
end

local get_wait_num = function(side,num)
	return function()
		if side > 0 then
			if num >= table.getn(left_side) then
				return -1
			end
			local index = (num + left_next_index-1) % table.getn(left_side) + 1
			local num = left_side[index]
			if num == kicker_number then return -1 end
			return num
		else
			if num >= table.getn(right_side) then
				return -1
			end
			local index = (num + right_next_index-1) % table.getn(right_side) + 1
			local num = right_side[index]
			if num == kicker_number then return -1 end
			return num
		end
	end
end

local get_wait_pos = function(side,num)
	return function()
		local k = power()() / 30
		if k < 0.3 then 
			k = 0.3
		elseif k > 1 then
			k = 1
		end
		local pos = CENTER+(OFFSET*k+ROBOT_OFFSET*(num+1))*side
		if num == -1 then
			return pos
		end
		return fixPos(pos)
	end
end

local get_wait_dir = function(side,num)
	return function()
		-- local pos = CENTER+(OFFSET+ROBOT_OFFSET*num)*side
		local pos = CENTER+(OFFSET)*side
		local d = (CENTER-pos):dir()
		return d
	end
end

local init = function()
	exist_nums = {}
	for i=0,param.maxPlayer-1 do
		if player.valid(i) then
			table.insert(exist_nums,i)
			if append_side > 0 then
				table.insert(left_side,i)
			else
				table.insert(right_side,i)
			end
			append_side = -append_side
		end
	end
	if table.getn(exist_nums) <= 0 then
		print("Error : no robots in field?")
	end
	kicker_number = left_side[table.getn(left_side)]
	kicker_side = 1
	kick_power = 4000
end

local process = function()

end

local STATE = 1
local FETCH_BALL = 1
local WAIT_KICK = 2
local GOTO_POS=3
local ONLY_GETBALL=4
local cnt = 1
local set_next_func = function()
	if kicked == true then
		return
	end
	kicked = true
	kicker_side = -kicker_side
	local lens = table.getn(exist_nums)
	local next_kicker = 0
	if kicker_side > 0 then
		next_kicker = left_side[left_next_index]
		left_next_index = left_next_index % table.getn(left_side) + 1
		if left_next_index == 1 then
			nkick = nkick + 1 
		end
	else
		next_kicker = right_side[right_next_index]
		right_next_index = right_next_index % table.getn(right_side) + 1
	end
	if not(kicker_number == last_number) then
		-- cnt = cnt + 1
		last_number = kicker_number
		last_pos = CGeoPoint:new_local(ball.posX(),ball.posY())
	end
	kicker_number = next_kicker
	
end

local KICKER_TASK = function()
	target_pos = CENTER
	wait_pos = get_wait_pos(kicker_side, -1)()

	local goto_dir = (target_pos - wait_pos):dir()

	local dist = player.pos(kicker_number):dist(wait_pos)
	local ball_dist = ball.toPointDist(wait_pos)
	local dir_diff = Utils.Normalize(player.dir(kicker_number)-goto_dir)
	local infraredOn = player.infraredCount(kicker_number)
	debugEngine:gui_debug_msg(CGeoPoint(-4000,600),string.format("infraredOn:%.2f",infraredOn),3)

	if ball_dist < 200 and infraredOn<=10 then --防止球在目标点但不在嘴里 fetchball不拿球
		STATE = ONLY_GETBALL
	
	elseif player.kickBall(kicker_number) or infraredOn <= 2 then
		STATE = FETCH_BALL
	elseif infraredOn > 20 and dist < 200 then
		debugEngine:gui_debug_msg(CGeoPoint(-4000,1000),string.format("dirdiff:%.5f",dir_diff),3)
		debugEngine:gui_debug_msg(CGeoPoint(-4000,1200),string.format("rotvel:%.5f",player.rotVel(kicker_number)),3)
		STATE = GOTO_POS
		-- debugEngine:gui_debug_msg(CGeoPoint(-5500,2000),"go to pos",3)
		-- print("go to pos")
		if dist < 200 then
			-- print("get pos")
			if bufcnt( math.abs(dir_diff) < math.pi/180*8, 20, 1000) and player.rotVel(kicker_number) < 0.2 then
				-- print("wait kick")
				-- debugEngine:gui_debug_msg(CGeoPoint(-5500,2200),"wait kick",3)
				STATE = WAIT_KICK
			end
		end
	end
	debugEngine:gui_debug_msg(CGeoPoint(-4000,1400),string.format("state:%d",STATE),3)
	debugEngine:gui_debug_msg(CGeoPoint(-4000,1600),string.format("power:%.2f",power()()),3)
	debugEngine:gui_debug_msg(CGeoPoint(-4000,800),string.format("dist:%.2f",ball.toPointDist(last_pos)),3)
	-- debugEngine:gui_debug_msg(CGeoPoint(-4000,700),string.format("cnt:%d",cnt),3)
	debugEngine:gui_debug_x(last_pos,3)
	if STATE == FETCH_BALL then
		debugEngine:gui_debug_msg(CGeoPoint(-5500,1800),"fetch ball",3)
		return task.fetchBall(wait_pos,_,true)
	elseif STATE == GOTO_POS then
		debugEngine:gui_debug_msg(CGeoPoint(-5500,2000),"go to pos",3)
		return task.goCmuRush(wait_pos,goto_dir,_,flag.dribbling)
	elseif STATE == WAIT_KICK then
		debugEngine:gui_debug_msg(CGeoPoint(-5500,2200),"wait kick",3)
		return task.zget(target_pos,_,power(),KICK_FLAG)
	elseif STATE == ONLY_GETBALL then
		-- local only_getball_flag = flag.dribble + flag.rush
		-- if bufcnt( math.abs(dir_diff) < math.pi/180*8, 20, 1000) and player.rotVel(kicker_number) < 0.2 then
		-- 	only_getball_flag = only_getball_flag + KICK_FLAG
		-- end
		-- return task.zget(target_pos,_,power(),only_getball_flag)
		if infraredOn < 10 then
			debugEngine:gui_debug_msg(CGeoPoint(-5500,2400),"only get ball",3)
			return task.zget(target_pos)
		else
			debugEngine:gui_debug_msg(CGeoPoint(-5500,2600),"only get ball goCmuRush",3)
			return task.goCmuRush(wait_pos,goto_dir,_,flag.dribbling)
		end
	end
end

local printDebug = function()
	local left_debug = "left : "
	for i=1,table.getn(left_side) do
		left_debug = left_debug .. left_side[i] .. " "
	end
	local right_debug = "right : "
	for i=1,table.getn(right_side) do
		right_debug = right_debug .. right_side[i] .. " "
	end
	-- print(left_debug)
	-- print(right_debug)
	-- print("index : ",left_next_index,right_next_index)
	print("kicker : ",kicker_number,"side : ",kicker_side, "kick power",(power())())
	local left_stand = "lstan : "
	for i=0,7 do
		left_stand = left_stand .. get_wait_num(1,i)() .. " "
	end
	local right_stand = "rstan : "
	for i=0,7 do
		right_stand = right_stand .. get_wait_num(-1,i)() .. " "
	end
	-- print(left_stand)
	-- print(right_stand)
	-- print("-----------------------")
end

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
		init()
		printDebug()
		return "test"
	end,
	match = ""
},

["run"] = {
	switch = function()
		-------------- use for debugging
		if bufcnt(true,60) then
			printDebug()
			set_next_func()
			return "run"
		else
			kicked = false
		end
	end,
	-- [0] = KICKER_TASK,
	match = ""
},

["test"] = {
	switch = function()
		if player.kickBall(kicker_number) then
			set_next_func()
			printDebug()
			return "test"
		else
			debugEngine:gui_debug_msg(kick_target,string.format("%d",(power())()),3)
			kicked = false
		end
	end,
	[get_kicker_num] = KICKER_TASK,
	[get_wait_num(-1,0)] = task.goCmuRush(get_wait_pos(-1,0),get_wait_dir(-1,0),_,FLAG),
	[get_wait_num(-1,1)] = task.goCmuRush(get_wait_pos(-1,1),get_wait_dir(-1,1),_,FLAG),
	[get_wait_num(-1,2)] = task.goCmuRush(get_wait_pos(-1,2),get_wait_dir(-1,2),_,FLAG),
	[get_wait_num(-1,3)] = task.goCmuRush(get_wait_pos(-1,3),get_wait_dir(-1,3),_,FLAG),
	[get_wait_num(-1,4)] = task.goCmuRush(get_wait_pos(-1,4),get_wait_dir(-1,4),_,FLAG),
	[get_wait_num(-1,5)] = task.goCmuRush(get_wait_pos(-1,5),get_wait_dir(-1,5),_,FLAG),
	[get_wait_num(-1,6)] = task.goCmuRush(get_wait_pos(-1,6),get_wait_dir(-1,6),_,FLAG),
	[get_wait_num( 1,0)] = task.goCmuRush(get_wait_pos( 1,0),get_wait_dir( 1,0),_,FLAG),
	[get_wait_num( 1,1)] = task.goCmuRush(get_wait_pos( 1,1),get_wait_dir( 1,1),_,FLAG),
	[get_wait_num( 1,2)] = task.goCmuRush(get_wait_pos( 1,2),get_wait_dir( 1,2),_,FLAG),
	[get_wait_num( 1,3)] = task.goCmuRush(get_wait_pos( 1,3),get_wait_dir( 1,3),_,FLAG),
	[get_wait_num( 1,4)] = task.goCmuRush(get_wait_pos( 1,4),get_wait_dir( 1,4),_,FLAG),
	[get_wait_num( 1,5)] = task.goCmuRush(get_wait_pos( 1,5),get_wait_dir( 1,5),_,FLAG),
	[get_wait_num( 1,6)] = task.goCmuRush(get_wait_pos( 1,6),get_wait_dir( 1,6),_,FLAG),
	[get_wait_num( 1,7)] = task.goCmuRush(get_wait_pos( 1,7),get_wait_dir( 1,7),_,FLAG),
	match = ""
},

name = "TestKeke",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
