# Kun2_Lite

&copy; Mark 2021/05/17




1. Delete files in cpp layer
2. No bugs in cpp layer, maybe interface problems in lua layer 
3. git status:

```assembly
	modified:   Medusa/Medusa.pro
	modified:   Medusa/src/Algorithm/BallStatus.cpp
	deleted:    Medusa/src/Algorithm/PenaltyPosCleaner.cpp
	deleted:    Medusa/src/Algorithm/PenaltyPosCleaner.h
	modified:   Medusa/src/LuaModule/LuaModule.cpp
	modified:   Medusa/src/LuaModule/global.pkg
	modified:   Medusa/src/LuaModule/taskmediator.pkg
	modified:   Medusa/src/LuaModule/worldmodel.pkg
	modified:   Medusa/src/LuaModule/zeus.pkg
	modified:   Medusa/src/Main/Global.cpp
	modified:   Medusa/src/Main/Global.h
	modified:   Medusa/src/Main/TaskMediator.h
	modified:   Medusa/src/Main/zeus_main.cpp
	modified:   Medusa/src/OtherLibs/cmu/obstacle.cpp
	modified:   Medusa/src/PathPlan/ObstacleNew.cpp
	deleted:    Medusa/src/PointCalculation/CornerAreaPos.cpp
	deleted:    Medusa/src/PointCalculation/CornerAreaPos.h
	deleted:    Medusa/src/PointCalculation/DefPos1G2D.cpp
	deleted:    Medusa/src/PointCalculation/DefPos1G2D.h
	deleted:    Medusa/src/PointCalculation/DefPos2015.cpp
	deleted:    Medusa/src/PointCalculation/DefPos2015.h
	deleted:    Medusa/src/PointCalculation/IndirectDefender.cpp
	deleted:    Medusa/src/PointCalculation/IndirectDefender.h
	deleted:    Medusa/src/PointCalculation/MarkingPosV2.cpp
	deleted:    Medusa/src/PointCalculation/MarkingPosV2.h
	deleted:    Medusa/src/PointCalculation/TandemPos.cpp
	deleted:    Medusa/src/PointCalculation/TandemPos.h
	modified:   Medusa/src/Strategy/defence/EnemyDefendTacticArea.cpp
	deleted:    Medusa/src/Strategy/skill/AdvanceBallV1.cpp
	deleted:    Medusa/src/Strategy/skill/AdvanceBallV1.h
	deleted:    Medusa/src/Strategy/skill/AdvanceBallV2.cpp
	deleted:    Medusa/src/Strategy/skill/AdvanceBallV2.h
	modified:   Medusa/src/Strategy/skill/ChaseKickV2.cpp
	modified:   Medusa/src/Strategy/skill/Factory.cpp
	modified:   Medusa/src/Strategy/skill/Factory.h
	modified:   Medusa/src/Strategy/skill/GotoPosition.cpp
	modified:   Medusa/src/Strategy/skill/GotoPositionNew.cpp
	modified:   Medusa/src/Strategy/skill/GotoPositionV3.cpp
	deleted:    Medusa/src/Strategy/skill/Marking.cpp
	deleted:    Medusa/src/Strategy/skill/Marking.h
	deleted:    Medusa/src/Strategy/skill/PenaltyDef2017V2.cpp
	deleted:    Medusa/src/Strategy/skill/PenaltyDef2017V2.h
	modified:   Medusa/src/Strategy/skill/SmartGotoPosition.cpp
	modified:   Medusa/src/Strategy/skill/SmartGotoPositionV3.cpp
	modified:   Medusa/src/Strategy/skill/ZBlocking.cpp
	modified:   Medusa/src/Strategy/skill/ZChaseKick.cpp
	modified:   Medusa/src/Strategy/skill/zback.cpp
	modified:   Medusa/src/Strategy/skill/zback.h
	deleted:    Medusa/src/Utils/DefendUtils.cpp
	deleted:    Medusa/src/Utils/DefendUtils.h
	modified:   Medusa/src/Utils/NormalPlayUtils.cpp
	modified:   Medusa/src/Wireless/PlayerCommandV2.cpp
	modified:   Medusa/src/WorldModel/WorldModel.h
	modified:   Medusa/src/WorldModel/WorldModel_lua.cpp
	modified:   ZBin/lua_scripts/Config.lua
	modified:   ZBin/lua_scripts/SelectPlay.lua
	modified:   ZBin/lua_scripts/play/Test/TestRun.lua
	modified:   ZBin/lua_scripts/worldmodel/task.lua
```



