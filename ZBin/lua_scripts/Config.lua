IS_TEST_MODE = CGetSettings("ZAlert/IsTestMode","Bool")
IS_SIMULATION = CGetIsSimulation()
USE_SWITCH = false
USE_AUTO_REFEREE = false
OPPONENT_NAME = "Other"
SAO_ACTION = CGetSettings("Alert/SaoAction","Int")
IS_YELLOW = CGetSettings("ZAlert/IsYellow","Bool")
IS_RIGHT = CGetSettings("ZAlert/IsRight", "Bool")
DEBUG_MATCH = CGetSettings("Debug/RoleMatch","Bool")
gStateFileNameString = string.format(os.date("%Y%m%d%H%M"))
Goalie = CGetSettings("MessiNew/ourGoalie","Int")
gTestPlay = "TestRectangle"
-- gTestPlay = "TestNewMessi"
-- gTestPlay = "TestZGetNew"
gTestPlay = "TestRegulation"
-- gTestPlay = "TestReguZbreak"
-- gTestPlay = "TestForFrictionAuto"
-- gTestPlay = "TestGoalie"
-- gTestPlay = "TestChaseKick"
-- gTestPlay = "TestWs" 
gTestPlay = "TestKeke"
-- gTestPlay = "TestVecControl"
-- gTestPlay = "TestMove"
-- gTestPlay = "TestZGETTouch"
-- gTestPlay = "TestBack"
-- gTestPlay = "TestGamepad"
-- gTestPlay = "TestBreak"
-- gTestPlay = "TestSelfPassNew"
-- gTestPlay = "TestRun"
-- gTestPlay = "TestDefend"
-- gTestPlay = "TestRotate"
-- gTestPlay = "TestSelfPassDebug"
-- gTestPlay = "TestBallSpeedDecay"
-- gTestPlay = "TestInterceptPredict"
-- gTestPlay = "TestIMU"
-- gTestPlay = "TestBackCenterRound"
-- gTestPlay = "TestOpenSpeed"
-- gTestPlay = "TestMicroMove"

gRoleFixNum = {
        
        ["Kicker"]   = {1},
        ["Goalie"]   = {Goalie},
        -- ["Goalie"]   = {13},
        -- ["Receiver"] = {} match before rolematch in messi by wangzai
}

-- 用来进行定位球的保持
-- 在考虑智能性时用table来进行配置，用于OurIndirectKick
gOurIndirectTable = {
        -- 在OurIndirectKick控制脚本中可以进行改变的值
        -- 上一次定位球的Cycle
        lastRefCycle = 0,
        -- 通过换人区的车号 added by zak
        rotationNum = 0
}

-- moved all tables to tactic.lua
