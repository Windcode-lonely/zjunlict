local BOUNDING_X_MIN = -6270
local BOUNDING_X_MAX = 6270
local slide_a = 650/2
-- local slide_a = 1520/2
local bound_r_x = 0.85
local bound_r_y = 1
local wall_chip_time_ratio = 0.07/1000
local bound_float = 0.5
local ground_ratio = 0.47
local ground_ratio2 = 0.22
local STATE_SLIDE = 0
local STATE_FLOAT = 1
local STATE_BRAKE = 2
local state = STATE_SLIDE

local predict = function(vel,pos)
    local ballVel = vel
    local ballPos = pos
    local t0 = 0
    local distX = 0
    if ballVel:x() > 0 then
        distX = BOUNDING_X_MAX - ballPos:x()
    else
        distX = BOUNDING_X_MIN - ballPos:x()
    end
    local movingDist = distX*ballVel:mod()/ballVel:x()
    if movingDist > ballVel:mod2()/2/slide_a then
        return
    end
    local boundingPos = ballPos + Utils.Polar2Vector(movingDist,ballVel:dir())
    local boundingT = 1/slide_a*(ballVel:mod()-math.sqrt(ballVel:mod2()-2*slide_a*movingDist))
    local boundingVelMod = ballVel:mod() - boundingT*slide_a
    local boundingBeforVel = Utils.Polar2Vector(boundingVelMod,ballVel:dir())
    local boundingVel = CVector(-bound_r_x*boundingBeforVel:x(),bound_r_y*boundingBeforVel:y())
    local wallChipTime = boundingVelMod*wall_chip_time_ratio
    local wallChipPoint = boundingPos+boundingVel*wallChipTime
    -- local timeAfterBounding = boundingVelMod/slide_a
    local velAfterChipMod = boundingVel:mod()*ground_ratio
    local velAfterChip = Utils.Polar2Vector(velAfterChipMod,(boundingBeforVel*ground_ratio2+boundingVel):dir())
    local t2 = velAfterChipMod/slide_a
    local slideDistAfterChip = t2*t2*slide_a/2
    local finalPos = wallChipPoint+Utils.Polar2Vector(slideDistAfterChip,velAfterChip:dir())
    debugEngine:gui_debug_line(ballPos, boundingPos)
    debugEngine:gui_debug_msg(boundingPos,"boundingPos")
    debugEngine:gui_debug_line(boundingPos,boundingPos+boundingVel)

    debugEngine:gui_debug_x(wallChipPoint,2)
    debugEngine:gui_debug_msg(wallChipPoint,"wallChipPoint",2)
    debugEngine:gui_debug_line(boundingPos,wallChipPoint,2)

    debugEngine:gui_debug_line(wallChipPoint,finalPos,3)
    debugEngine:gui_debug_x(finalPos,3)
    debugEngine:gui_debug_msg(finalPos,"finalPos",3)

end

gPlayTable.CreatePlay{

firstState = "test",

["test"] = {
	switch = function()
        predict(ball.vel(),ball.pos())
	end,
	match = ""
},
name = "TestBallBoundingModel",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
