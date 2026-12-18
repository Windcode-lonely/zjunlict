-- zak modify 2022/12/8: choose between penalty and shootout automatically
-- if ball.posX() < 0 then
-- 	gCurrentPlay = gOppoConfig.PenaltyDef
-- else
-- 	gCurrentPlay = gOppoConfig.ShootoutDef
-- end
-- zak modify 2023/5/11: now penalty and shoot out use same script, both being big penalty
gCurrentPlay = gOppoConfig.PenaltyDef