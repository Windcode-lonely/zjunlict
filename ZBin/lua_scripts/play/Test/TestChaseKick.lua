local BALL_START_POS = CGeoPoint:new_local(-1200, 0)
local SHOOT_TARGET = CGeoPoint:new_local(param.pitchLength / 2.0, 0)
local WAIT_DIST = 650
local KICK_POWER = 6500
local KICK_PRECISION = 0.5
local PREPARE_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
local CHASE_FLAG = flag.kick

local function shootDir()
	return (SHOOT_TARGET - ball.pos()):dir()
end

local function waitPos()
	return ball.pos() + Utils.Polar2Vector(-WAIT_DIST, shootDir())
end

local function drawDebug(state)
	debugEngine:gui_debug_x(BALL_START_POS, 1)
	debugEngine:gui_debug_msg(BALL_START_POS + CVector:new_local(80, 80), "BALL", 1)
	debugEngine:gui_debug_x(waitPos(), 2)
	debugEngine:gui_debug_msg(waitPos() + CVector:new_local(80, 80), "WAIT", 2)
	debugEngine:gui_debug_x(SHOOT_TARGET, 3)
	debugEngine:gui_debug_msg(SHOOT_TARGET + CVector:new_local(-600, 120), "TARGET", 3)
	debugEngine:gui_debug_line(ball.pos(), SHOOT_TARGET, 3)
	debugEngine:gui_debug_msg(CGeoPoint:new_local(-2500, -1200), "TestChaseKick: " .. state, 4)
end

gPlayTable.CreatePlay{

firstState = "prepare",

["prepare"] = {
	switch = function()
		drawDebug("prepare")
		if bufcnt(ball.toPointDist(BALL_START_POS) < 200, 20) then
			return "wait"
		end
	end,
	Kicker = task.fetchBall(BALL_START_POS, _, true),
	match = ""
},

["wait"] = {
	switch = function()
		drawDebug("wait")
		if bufcnt(player.toTargetDist("Kicker") < 120 and ball.toPointDist(BALL_START_POS) < 250, 20) then
			return "chase"
		end
	end,
	Kicker = task.goCmuRush(waitPos, shootDir, _, PREPARE_FLAG),
	match = ""
},

["chase"] = {
	switch = function()
		drawDebug("chase")
		if bufcnt(player.kickBall("Kicker"), 1, 180) then
			return "reset"
		end
	end,
	Kicker = task.chaseKickV3(SHOOT_TARGET, waitPos, KICK_POWER, CHASE_FLAG, _, KICK_PRECISION),
	match = ""
},

["reset"] = {
	switch = function()
		drawDebug("reset")
		if bufcnt(ball.toPointDist(BALL_START_POS) > 800, 30, 120) then
			return "prepare"
		end
	end,
	Kicker = task.stop(),
	match = ""
},

name = "TestChaseKick",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
