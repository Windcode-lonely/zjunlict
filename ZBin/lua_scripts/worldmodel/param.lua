module(..., package.seeall)

-- maxPlayer   = 12
-- pitchLength = 600
-- pitchWidth  = 400
-- goalWidth = 70
-- goalDepth = 20
-- freeKickAvoidBallDist = 50
-- playerRadius	= 9
-- penaltyWidth    = 195
-- penaltyDepth	= 80
-- penaltyRadius	= 80
-- penaltySegment	= 35
-- playerFrontToCenter = 7.6
-- lengthRatio	= 1.5
-- widthRatio	= 1.5
-- stopRatio = 1.1

if playerNum == 6 then
-- 6v6
    maxPlayer   = 16
    pitchLength = 9000
    pitchWidth  = 6000
    goalWidth = 1000
    goalDepth = 180
    freeKickAvoidBallDist = 500
    playerRadius	= 90
    penaltyWidth    = 2000
    penaltyDepth	= 1000
    penaltyRadius	= 500
    penaltySegment	= 500
    playerFrontToCenter = 76
    lengthRatio	= 1.5
    widthRatio	= 1.5
    stopRatio = 1.1
    frameRate = 75
elseif playerNum == 8 then
-- -- 8v8
    maxPlayer   = 16
    pitchLength = 12000
    pitchWidth  = 9000
    goalWidth = 1200
    goalDepth = 200
    freeKickAvoidBallDist = 500
    playerRadius	= 90
    penaltyWidth    = 2400
    penaltyDepth	= 1200
    penaltyRadius	= 1000
    penaltySegment	= 500
    playerFrontToCenter = 76
    lengthRatio	= 1.5
    widthRatio	= 1.5
    stopRatio = 1.1
    frameRate = 75
elseif playerNum == 11 then
-- 11v11
    maxPlayer   = 16
    pitchLength = 12000
    pitchWidth  = 9000
    goalWidth = 1800
    goalDepth = 200
    freeKickAvoidBallDist = 500
    playerRadius	= 90
    penaltyWidth    = 3600
    penaltyDepth	= 1800
    penaltyRadius	= 1000
    penaltySegment	= 500
    playerFrontToCenter = 76
    lengthRatio	= 1.5
    widthRatio	= 1.5
    stopRatio = 1.1
    frameRate = 75
end
--~ -------------------------------------------
--~ used for defense
--~ -------------------------------------------
