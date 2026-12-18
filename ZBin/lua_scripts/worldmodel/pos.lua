module(..., package.seeall)

function specified(p)
	return function ()
		return p
	end
end

function LEADER_STOP_POS()
	local dir1 = (theirGoal() - ball.pos()):dir()
	local dir2 = (ball.pos() - ourGoal()):dir()
	local x1 = -param.pitchLength/3
	local x2 = param.pitchLength/3
	local x = ball.posX()
	idir = dir2
	if math.abs(ball.posY())<2500 then
		if x < x1  then
			idir = dir2 - math.pi/4
		elseif x > x2 then
			idir = dir2
		else
			idir = dir1 - math.pi/4*(x-x2)/(x2-x1)
		end
	end
	-- return ball.pos() + Utils.Polar2Vector(-600, idir)
	if x < -param.pitchLength / 4 then
		return ball.pos() + Utils.Polar2Vector(-600, idir)
	else
		return ball.pos() + Utils.Polar2Vector(-1500, idir)
	end
end

function ourGoal()
	return CGeoPoint:new_local(-param.pitchLength / 2.0, 0)
end

function theirGoal()
	return CGeoPoint:new_local(param.pitchLength / 2.0, 0)
end

function refStopAroundBall(isplace)
	local BLOCK_DIST = param.freeKickAvoidBallDist + param.playerRadius * 2
	local AWAY_DIST = 2.5 + param.playerRadius
	local BLOCK_ANGLE = math.asin(AWAY_DIST / BLOCK_DIST)*2.5
	local factor = ball.antiY
	if isplace then
		BLOCK_DIST = BLOCK_DIST + 200
	end

	local SIDE_POS = function()
		return ball.pos() + Utils.Polar2Vector(BLOCK_DIST, dir.ballToOurGoal() + factor()*BLOCK_ANGLE)
	end

	local INTER_POS = function()
		return ball.pos() + Utils.Polar2Vector(BLOCK_DIST, dir.ballToOurGoal() - factor()*BLOCK_ANGLE)
	end

	local MIDDLE_POS = function()
		return ball.pos() + Utils.Polar2Vector(BLOCK_DIST, dir.ballToOurGoal())
	end

	local SIDE2_POS = function()
		return ball.pos() + Utils.Polar2Vector(BLOCK_DIST, dir.ballToOurGoal() + 2*factor()*BLOCK_ANGLE)
	end

	local INTER2_POS = function()
		return ball.pos() + Utils.Polar2Vector(BLOCK_DIST, dir.ballToOurGoal() - 2*factor()*BLOCK_ANGLE)
	end

	return SIDE_POS, MIDDLE_POS, INTER_POS, SIDE2_POS, INTER2_POS
end

function backBall(p)
	return function ()
		local targetP = CGeoPoint:new_local(p:x(), ball.antiY()*p:y())
		return  ball.pos() + Utils.Polar2Vector(18, Utils.Normalize((ball.pos() - targetP):dir()))
	end
end

function playerBest()
	local robotNum = skillUtils:getOurBestPlayer()
	if robotNum >0 and robotNum <= param.maxPlayer then
		return player.pos(robotNum)
	else
		return ball.pos()
	end
end

function fakeDown(p)
	local factor

	return function ()
		if ball.posY() > 10 then
			factor = -1
		else
			factor = 1
		end
		local targetP = CGeoPoint:new_local(p:x(), factor * p:y())
		local standVec = (targetP - ball.pos()):rotate(factor * math.pi * 100 / 180)
		return ball.pos() + Utils.Polar2Vector(30, standVec:dir())
	end
end

function multiBackPos(guardNum, index)
	return function()
		return guardpos:backPos(guardNum, index)
	end
end

function advance()
	if false then
		return ball.pos()
	else
		local robotNum = skillUtils:getOurBestPlayer()
		if Utils.PlayerNumValid(robotNum) then
			return player.pos(robotNum)
		else
			return ball.pos()
		end
	end
end

function defendHeadPos(middlePoint)
	return function()
		local antiY = 0
		if ball.pos():y() > 0 then
			antiY = 1
		else if ball.pos():y() < 0 then
				antiY = -1
			else 
				antiY = 0
				print("[pos.lua] -> ball.pos():y() == 0")
			end
		end
		local basePoint = CGeoPoint:new_local(-param.pitchLength/2.0 + param.penaltyDepth + param.penaltySegment, antiY * (param.penaltyWidth/2.0))

		if antiY == 0 then -- impossible
			return CGeoPoint:new_local(-param.pitchLength/2.0 + param.penaltyDepth + param.playerRadius, 0)
		end

		local radius = param.penaltySegment
		-- local middlePoint = CGeoPoint:new_local(-param.pitchLength/2.0 + param.penaltyDepth + param.penaltySegment, 0)
		local dirSegment = CVector:new_local(middlePoint - ball.pos()):dir()
		local retPoint  = middlePoint + Utils.Polar2Vector(radius, dirSegment)
		debugEngine:gui_debug_x(retPoint)
		debugEngine:gui_debug_x(middlePoint)
		return retPoint
	end
end


function defendKickPos()
	return LEADER_STOP_POS()
end
--p1是防守半径，p2,p3是防对方车的区域，p4为防开球的模式。1为老模式，2为防止直接射门
-- function defendKickPos(p1,p2,p3,p4)
-- 	return function()
-- 		-- if p1==nil then
-- 			local radius = 65
-- 			local left = CGeoPoint:new_local(1000,-1000)
-- 			local right = CGeoPoint:new_local(-1000,1000)
-- 			local mode = 1
-- 			return DefendUtils.getIndirectDefender(radius,left,right,mode)
-- 		-- else
-- 		-- 	if type(p1) == "function" then
-- 		-- 		mp1 = p1()
-- 		-- 	else
-- 		-- 		mp1 = p1
-- 		-- 	end
-- 		-- 	if type(p2) == "function" then
-- 		-- 		mp2 = p2()
-- 		-- 	else
-- 		-- 		mp2 = p2
-- 		-- 	end
-- 		-- 	if type(p3) == "function" then
-- 		-- 		mp3 = p3()
-- 		-- 	else
-- 		-- 		mp3 = p3
-- 		-- 	end
-- 		-- 	if type(p4) == "function" then
-- 		-- 		mp4 = p4()
-- 		-- 	else
-- 		-- 		mp4 = p4
-- 		-- 	end
-- 		-- 	return DefendUtils.getIndirectDefender(mp1,mp2,mp3,mp4)
-- 		-- end
-- 	end
-- end

function testTwoKickOffPos1()
	local BLOCK_DIST = 30
	return function ()
		return ball.pos() + Utils.Polar2Vector(BLOCK_DIST, dir.theirGoalToBall())
	end
end

function testTwoKickOffPos2()
	local BLOCK_DIST = 30
	local AWAY_DIST = 7.5 + param.playerRadius
	local BLOCK_ANGLE = math.asin(AWAY_DIST / BLOCK_DIST)*2
	local factor = ball.antiY
	return function()
		return ball.pos() + Utils.Polar2Vector(BLOCK_DIST, dir.theirGoalToBall()+ factor()*BLOCK_ANGLE)
	end
end

function theirBestPlayer()
	local oppNum = skillUtils:getTheirBestPlayer()
	return enemy.pos(oppNum)
end

function getTandemPos(role)
	return function ()
		return world:getTandemPos(gRoleNum[role])
	end
end

-- x, y分别为相对于球的偏移量, yys 2014-06-11
function reflectPos(x, y)
	return function ()
	    if ball.posY()<0 then 
			return (ball.refAntiYPos(CGeoPoint:new_local(ball.posX() + x, -(math.abs(ball.posY()) + y) )))()
		end
		if ball.posY()>=0 then 
			return (ball.refSyntYPos(CGeoPoint:new_local(ball.posX() + x, math.abs(ball.posY()) + y )))()	
		end
	end
end

function reflectPassPos(role)
	return function ()
		return world:getReflectPos(gRoleNum[role])
	end
end

-- y表示在距离中线多远的地方做touch, yys 2014-06-20
function reflectTouchPos(role, y)
	return function ()
		return world:getReflectTouchPos(gRoleNum[role], y)
	end
end

-- 定位球传球点, yys 2014-06-16
function generateFreeKickPassPos(role)
	return function ()
		return ( player.pos(role) + Utils.Polar2Vector(param.playerRadius + 2, dir.shoot()(role)) )
	end
end

-- 根据touch所跑的跑位点, 计算需要传球的点 zhyaic 2014.6.28
-- p为传入的目Touch跑位点, p可以为返回值为坐标点的函数
function passForTouch(p)
	local length = 9.5*10
	--local length = 9.33 -- 2017年伊朗赛前测量
	-- local length = 9.33+2 --gty改
	if type(p) == "function" then
		return function ()
			return p() + Utils.Polar2Vector(length, dir.posToTheirGoal(p()))
		end
	else
		return p + Utils.Polar2Vector(length, dir.posToTheirGoal(p))
	end
end

function chipPassForTouch(p)
	local length = 10
	--local length = 9.33 -- 2017年伊朗赛前测量
	-- local length = 9.33+2 --gty改
	if type(p) == "function" then
		return function ()
			return p() + Utils.Polar2Vector(length, dir.posToTheirGoal(p()))
		end
	else
		return p + Utils.Polar2Vector(length, dir.posToTheirGoal(p))
	end
end

function passForHead(p)
	if type(p) == "function" then
		return function ()
			return p() + Utils.Polar2Vector(1, dir.posToTheirGoal(p()))
		end
	else
		return p + Utils.Polar2Vector(1, dir.posToTheirGoal(p))
	end
end

-- 利用图像使车消失的点. 传入第一辆车的位置和角度,返回第二辆(会消失的那辆)的坐标,角度在dir.lua里,
-- i表示用车的左边顶还是右边顶,-1表示左边,1表示右边(球在右边，若球在右边则-1表示右边,1表示左边)
-- 若pos为函数,dir最好也是函数
function disappearPos(pos, dir, i)
	if i == -1 then
		if type(pos) == "function" then
			if type(dir) == "function" then
				return function ()
					return pos() + Utils.Polar2Vector(15.0, Utils.Normalize(dir() + (ball.posY() > 0 and 1 or -1) * math.pi / 4))
				end
			else
				return function ()
					return pos() + Utils.Polar2Vector(15.0, Utils.Normalize(dir + (ball.posY() > 0 and 1 or -1) * math.pi / 4))
				end
			end
		else
			if type(dir) == "function" then
				return pos + Utils.Polar2Vector(15.0, Utils.Normalize(dir() + (ball.posY() > 0 and 1 or -1) * math.pi / 4))
			else
				return pos + Utils.Polar2Vector(15.0, Utils.Normalize(dir + (ball.posY() > 0 and 1 or -1) * math.pi / 4))
			end
		end
	elseif i == 1 then
		if type(pos) == "function" then
			if type(dir) == "function" then
				return function ()
					return pos() + Utils.Polar2Vector(15.0, Utils.Normalize(dir() + (ball.posY() > 0 and -1 or 1) * math.pi / 4))
				end
			else
				return function ()
					return pos() + Utils.Polar2Vector(15.0, Utils.Normalize(dir + (ball.posY() > 0 and -1 or 1) *  math.pi / 4))
				end
			end
		else
			if type(dir) =="function" then
				return pos + Utils.Polar2Vector(15.0, Utils.Normalize(dir() + (ball.posY() > 0 and -1 or 1) *  math.pi / 4))
			else
				return pos + Utils.Polar2Vector(15.0, Utils.Normalize(dir + (ball.posY() > 0 and -1 or 1) *  math.pi / 4))
			end
		end
	end
end


function getReceivePos()
	local rPos = function ()
		return messinew:getReceiverPos()
	end
	return rPos
end

function getLeaderWaitPos()
	local lPos = function ()
		return messinew:getLeaderWaitPos()
	end
	return lPos
end

function getOtherPos(i)
	local oPos = function ()
		return messinew:getOtherPos(i)
	end
	return oPos
end

function getFreekickDefPos(i)
	local fPos = function ()
		return messinew:getFreekickDefPos(i)
	end
	return fPos
end

function getPassPos()
	local rPos = function ()
		return messinew:getTarget()
	end
	return rPos
end

function getBackPos()
	local bPos = function ()
		local bx
		local by
		if ball.posX()> 0 then
			bx = - param.pitchLength / 6 * (1 - (ball.posX() / (param.pitchLength / 2)))
			by = ball.posY() / (param.pitchWidth / 2) * (2 * (param.pitchWidth / 2) / 3)
		elseif ball.posY() > 0 then
			bx = - param.pitchLength / 12
			by = - param.pitchWidth / 4
		else
			bx = - param.pitchLength / 12
			by =   param.pitchWidth / 4
		end
		return CGeoPoint:new_local(bx, by)
	end
	return bPos
end


function goaliePos()
    return CGeoPoint:new_local(-param.pitchLength/2 + param.penaltyDepth + 100, 0)
end