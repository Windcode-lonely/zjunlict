local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle

local linePos = function(num)
    return CGeoPoint:new_local(param.pitchLength/2 + 100, -param.pitchWidth / 2 + (num - 1) * 325)
end

local kicker = -1
local keeper = -1

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function ()
        if cond.isNormalStart() then
			if enemy.closestToPos(ball.pos()) ~= nil then
				kicker = enemy.closestToPos(ball.pos())
			end
			if gRoleFixNum["Goalie"][1] ~= nil then
				keeper = gRoleFixNum["Goalie"][1]
			end
            return "Threaten"
        end
    end,
    Leader   = task.goCmuRush(linePos(1), -math.pi, _, DSS_FLAG),
	Receiver = task.goCmuRush(linePos(2), -math.pi, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(3), -math.pi, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(4), -math.pi, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(5), -math.pi, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(6), -math.pi, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(7), -math.pi, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(8), -math.pi, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(9), -math.pi, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(10), -math.pi, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

["Threaten"] = {
    switch = function ()
		if messinew:getTheyChip() then
			return "ZGoalie"
		end
        if player.toTargetDist("Goalie") < 400 then
            return "Cower"
        end
    end,
	Leader   = task.stop(),
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth - 300, 0), 0, _), --wang lijie change
    match    = "{LRAFMCTBSD}"
},

["Cower"] = {
    switch = function ()
		if messinew:getTheyChip() and player.toTargetDist("Goalie") < 400 then
			return "ZGoalie"
		end
        if player.toTargetDist("Goalie") < 300 then
            return "Defend"
        end
    end,
	Leader   = task.stop(),
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(), 
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _), --wang lijie change
    match    = "{LRAFMCTBSD}"
},

["Defend"] = {
    switch = function ()
		if messinew:getTheyChip() then
			return "ZGoalie"
		end
        if messinew:keeperComeOut() then
            return "ComeOut"
        end
    end,
	Leader   = task.stop(),
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.zgoalie(CGeoPoint:new_local(0, 0), 4000, flag.force_kick + flag.kick + flag.chip + flag.dribble), --wang lijie change
    match    = "{LRAFMCTBSD}"
},

["ZGoalie"] = {
    switch = function ()
		if messinew:keeperComeOut() then
            return "ComeOut"
        end
        if bufcnt(true, 20) and (ball.posX() < -param.pitchLength / 10 or enemy.posX(kicker) < -param.pitchLength / 10) then
            return "ComeOut"
        end
    end,
	Leader   = task.stop(),
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.zgoalie(CGeoPoint:new_local(0, 0), 4000, flag.force_kick + flag.kick + flag.chip + flag.dribble), --wang lijie change
    match    = "{LRAFMCTBSD}"
},

["ComeOut"] = {
    switch = function ()
        
    end,
    Leader   = task.stop(),
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.zget(_,_,_,flag.norush + flag.kick + flag.force_kick + flag.chip),
    match    = "{LRAFMCTBSD}"
},

name = "Ref_PenaltyDef_Jack",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}