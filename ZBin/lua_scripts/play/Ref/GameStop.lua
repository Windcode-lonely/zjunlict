-- if ball.refPosX() < -param.pitchLength/3 and math.abs(ball.refPosY()) > param.pitchWidth/3 then
-- 	gCurrentPlay = "Ref_Stop4CornerDef"
-- elseif ball.refPosX() > param.pitchLength/3 and math.abs(ball.refPosY()) > param.pitchWidth/3 then
-- 	gCurrentPlay = "Ref_Stop4CornerKick"
-- else
-- 	gCurrentPlay = "Ref_StopV2"
-- end

-- zak modify 2022/12/8: fit new other.lua
gCurrentPlay = gOppoConfig.Stop