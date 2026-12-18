local RUN_ROUNDS = 5
local ARRIVE_DIST = 100
local ARRIVE_BUF = 20
local PREPARE_BUF = 30
local FRAME_RATE = 60.0
local GOAL_X_OFFSET = 500

local goalieAcc = CGetSettings("CGotoPositionV2/MGoalieAcc", "Double")
local ourGoal = CGeoPoint:new_local(-param.pitchLength / 2 + GOAL_X_OFFSET, 0)
local theirGoal = CGeoPoint:new_local(param.pitchLength / 2 - GOAL_X_OFFSET, 0)
local RUN_FLAG = flag.allow_dss + flag.our_ball_placement

local roundCount = 0
local startCycle = 0
local totalTime = 0
local printedResult = false

local function acc()
	return goalieAcc
end

local function arrive()
	return player.toTargetDist("Goalie") < ARRIVE_DIST
end

local function showStatus()
	local usedTime = totalTime
	if startCycle > 0 and totalTime <= 0 then
		usedTime = (vision:getCycle() - startCycle) / FRAME_RATE
	end
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000, 1500), string.format("Round: %d/%d", roundCount, RUN_ROUNDS))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000, 1300), string.format("UsedTime: %.2f", usedTime))
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000, 1100), string.format("Goalie: %d Dist: %.0f", player.num("Goalie"), player.toTargetDist("Goalie")))
end

gPlayTable.CreatePlay{

firstState = "prepare",

["prepare"] = {
	switch = function()
		showStatus()
		if bufcnt(arrive(), PREPARE_BUF) then
			startCycle = vision:getCycle()
			roundCount = 0
			totalTime = 0
			printedResult = false
			return "toTheirGoal"
		end
	end,
	Goalie = task.goCmuRush(ourGoal, 0, acc, RUN_FLAG),
	match = "[G]"
},

["toTheirGoal"] = {
	switch = function()
		showStatus()
		if bufcnt(arrive(), ARRIVE_BUF) then
			return "toOurGoal"
		end
	end,
	Goalie = task.goCmuRush(theirGoal, math.pi, acc, RUN_FLAG),
	match = "[G]"
},

["toOurGoal"] = {
	switch = function()
		showStatus()
		if bufcnt(arrive(), ARRIVE_BUF) then
			roundCount = roundCount + 1
			if roundCount >= RUN_ROUNDS then
				totalTime = (vision:getCycle() - startCycle) / FRAME_RATE
				print(string.format("TestGoalShuttleRun finished: rounds=%d totalTime=%.2f seconds", RUN_ROUNDS, totalTime))
				printedResult = true
				return "finish"
			end
			return "toTheirGoal"
		end
	end,
	Goalie = task.goCmuRush(ourGoal, 0, acc, RUN_FLAG),
	match = "[G]"
},

["finish"] = {
	switch = function()
		showStatus()
		if not printedResult then
			print(string.format("TestGoalShuttleRun finished: rounds=%d totalTime=%.2f seconds", RUN_ROUNDS, totalTime))
			printedResult = true
		end
	end,
	Goalie = task.stop(),
	match = "[G]"
},

name = "TestGoalShuttleRun",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999

}
