--暂停脚本，我方暂停与敌方暂停都会调用，左右需要side调整

local StaticZHeight = 1000*1.414
local StaticZWidth = 1000

local ZHeight = StaticZHeight
local ZWidth = StaticZWidth

local cParams = {
    xMin = -3000,
    xMax = 3000,
    xSpeed = 300,
    xRatio = 1,
    yMin = -2000,
    yMax = 2000,
    ySpeed = 300,
    yRatio = -1,
    rotSpeed = 0.3,
    currentX = -1500,
    currentY = 0,
    currentDir = 0,
    shrinkMin = 0.9,
    shrinkMax = 2,
    shrink = 1,
    shrinkRatio = 1,
    shrinkSpeed = 0.005
}

local posList = {}

local TargetPos = function(n)
	return function()
        return posList[n+1]
    end
end

local stepUpdate = function()
    cParams.currentDir = cParams.currentDir + cParams.rotSpeed/param.frameRate
    if cParams.currentDir > 2*math.pi then
        cParams.currentDir = cParams.currentDir - 2*math.pi
    end
    cParams.currentX = cParams.currentX + cParams.xSpeed * cParams.xRatio/param.frameRate
    cParams.currentY = cParams.currentY + cParams.ySpeed * cParams.yRatio/param.frameRate
    if cParams.currentX > cParams.xMax then
        cParams.currentX = cParams.xMax
        cParams.xRatio = -1
    elseif cParams.currentX < cParams.xMin then
        cParams.currentX = cParams.xMin
        cParams.xRatio = 1
    end
    if cParams.currentY > cParams.yMax then
        cParams.currentY = cParams.yMax
        cParams.yRatio = -1
    elseif cParams.currentY < cParams.yMin then
        cParams.currentY = cParams.yMin
        cParams.yRatio = 1
    end
    cParams.shrink = cParams.shrink+cParams.shrinkRatio*cParams.shrinkSpeed
    if cParams.shrink > cParams.shrinkMax then
        cParams.shrinkRatio = -1
        cParams.shrink = cParams.shrinkMax
    elseif cParams.shrink < cParams.shrinkMin then
        cParams.shrinkRatio = 1
        cParams.shrink = cParams.shrinkMin
    end
    ZHeight = cParams.shrink*StaticZHeight
    ZWidth = cParams.shrink*StaticZWidth
    debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1000),'' .. cParams.shrink)

    -- 11 robot ,with position to format a uppercase 'Z' character
    local centerPoint = CGeoPoint:new_local(cParams.currentX,cParams.currentY)
    posList = {
        centerPoint,
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*1,cParams.currentDir+math.pi/4),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*2,cParams.currentDir+math.pi/4),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*2,cParams.currentDir+math.pi/4)+Utils.Polar2Vector(-ZWidth/3*1,cParams.currentDir+0),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*2,cParams.currentDir+math.pi/4)+Utils.Polar2Vector(-ZWidth/3*2,cParams.currentDir+0),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*2,cParams.currentDir+math.pi/4)+Utils.Polar2Vector(-ZWidth/3*3,cParams.currentDir+0),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*-1,cParams.currentDir+math.pi/4),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*-2,cParams.currentDir+math.pi/4),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*-2,cParams.currentDir+math.pi/4)+Utils.Polar2Vector(ZWidth/3*1,cParams.currentDir+0),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*-2,cParams.currentDir+math.pi/4)+Utils.Polar2Vector(ZWidth/3*2,cParams.currentDir+0),
        centerPoint + Utils.Polar2Vector(ZHeight/2/2*-2,cParams.currentDir+math.pi/4)+Utils.Polar2Vector(ZWidth/3*3,cParams.currentDir+0),
    }

end

local runFlag = flag.not_avoid_our_vehicle
gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
    switch = function()
        stepUpdate()
        return 'Z'
    end,
    match = ""
},

["Z"] = {
	switch = function ()
		stepUpdate()
	end,
	a = task.goCmuRush(TargetPos(0),0,1500,runFlag),
	b = task.goCmuRush(TargetPos(1),0,1500,runFlag),
	c = task.goCmuRush(TargetPos(2),0,1500,runFlag),
	d = task.goCmuRush(TargetPos(3),0,1500,runFlag),
	e = task.goCmuRush(TargetPos(4),0,1500,runFlag),
	f = task.goCmuRush(TargetPos(10),0,1500,runFlag),
	g = task.goCmuRush(TargetPos(6),0,1500,runFlag),
	h = task.goCmuRush(TargetPos(7),0,1500,runFlag),
	i = task.goCmuRush(TargetPos(8),0,1500,runFlag),
	j = task.goCmuRush(TargetPos(9),0,1500,runFlag),
	Goalie   = task.goCmuRush(TargetPos(5),0,1500,runFlag),
	match = "(abcdefghij)"
},

name = "Ref_GameOver2023",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
