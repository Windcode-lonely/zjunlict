local center = CGeoPoint:new_local(0,0)
local kicker_number = 15
local receiver_number = 14
local assister_list = {13,12,11,10,9,8,7,6,5,4,3,2,1,0}
local kickerState = "fetchBall"

local kicker = function()
    return kicker_number
end

local receiver = function()
    return receiver_number
end

local assister = function(n)
    return function()
        return assister_list[n]
    end
end


local getTotalN = function()
    return function()

        local total_n = 0
        for i = 0, 15, 1 do
            if player.valid(i) then
                total_n = total_n + 1
            end
        end
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0,200), "total_n: "..total_n)

        return total_n
    end
end

local changeKickerAndReceiver = function()
    -- add last kicker to assister_list
    table.insert(assister_list, 15 - kicker_number + 1, kicker_number)

    -- change kicker and receiver
    local total_n = getTotalN()()
    kicker_number = kicker_number - 1 <= 15 - total_n and 15 or kicker_number - 1
    receiver_number = receiver_number - 1 <= 15 - total_n and 15 or receiver_number - 1

    -- remove receiver from assister_list
    for i = 1, 15, 1 do
        if receiver_number == assister_list[i] then
            table.remove(assister_list, i)
        end
    end

    -- reset kicker state
    kickerState = "fetchBall"
end

local basic_radius = 250
local getPos = function(num)
    -- robots surrounding center circle

    return function()

        local total_n = getTotalN()
        local n = 0
        if type(num) == "function" then
            n = num()
        else
            n = num
        end

        local radius = basic_radius * total_n()
        local angle = 2*math.pi/total_n()
        local pos = center + Utils.Polar2Vector(radius, angle*n)
        return pos
    end
end

local getDir = function(num)
    return function()
        local n = 0
        if type(num) == "function" then
            n = num()
        else
            n = num
        end
        local pos = getPos(n)()

        if n == kicker_number then
            local receiver_pos = getPos(receiver_number)()
            return (receiver_pos - pos):dir()

        elseif n == receiver_number then
            local kicker_pos = getPos(kicker_number)()
            return (kicker_pos - pos):dir()
        else    
            return (center - pos):dir()
        end
    end
end

function CanPass()
	if player.dir(kicker) - player.toPlayerDir(receiver, kicker) > 0.5 then
		return false
	elseif player.dir(kicker) - player.toPlayerDir(kicker, receiver) < -0.5 then
		return false
	else
		return true
	end
end  

local getFlag = function()
	return function()
		-- if CanPass() == true then
        --     debugEngine:gui_debug_msg(CGeoPoint:new_local(0,600), "canpass=true")
		-- 	return flag.kick
		-- else
        --     debugEngine:gui_debug_msg(CGeoPoint:new_local(0,600), "canpass=false")
		-- 	return flag.safe + flag.dribble + flag.rush
		-- end
        return flag.kick
	end
end


local getKickerTask = function()
    return function()
        local toPosDist = ball.pos():dist(getPos(kicker)())
        -- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,200), "toPosDist: "..toPosDist)
        if toPosDist > 200 then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(0,400), "fetchBall")
            return task.fetchBall(getPos(kicker),_,true)
        else
            debugEngine:gui_debug_msg(CGeoPoint:new_local(0,400), "zget")
            kickerState = "zget"
            return task.zget(getPos(receiver)(),_,messinew:getPassVel()*0.42,getFlag(),_,1)
        end
    end
end

local getKickerState = function()
    return kickerState
end

local getThresRadius = function()
    return function()
        local total_n = getTotalN()()
        local switchThres = 0.7 -- 0.37
        return basic_radius * switchThres * total_n
    end
end


gPlayTable.CreatePlay{

firstState = "run",

["run"] = {
    switch = function()
        local listMsg = ""
        for i = 1, 16, 1 do
            listMsg = listMsg .. " " .. tostring(assister_list[i])
        end
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-1000,1200),listMsg)

        local thresRadius = getThresRadius()()
        debugEngine:gui_debug_arc(player.pos(receiver),thresRadius,0,2*math.pi)
        if(bufcnt(player.toBallDist(receiver) < thresRadius and getKickerState() == "zget", 30)) then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(0,800), "changeKickerAndReceiver  ")
            changeKickerAndReceiver()
        end
    end,
    [assister(1)] = task.goCmuRush(getPos(assister(1)), getDir(assister(1))),
    [assister(2)] = task.goCmuRush(getPos(assister(2)), getDir(assister(2))),
    [assister(3)] = task.goCmuRush(getPos(assister(3)), getDir(assister(3))),
    [assister(4)] = task.goCmuRush(getPos(assister(4)), getDir(assister(4))),
    [assister(5)] = task.goCmuRush(getPos(assister(5)), getDir(assister(5))),
    [assister(6)] = task.goCmuRush(getPos(assister(6)), getDir(assister(6))),
    [assister(7)] = task.goCmuRush(getPos(assister(7)), getDir(assister(7))),
    [assister(8)] = task.goCmuRush(getPos(assister(8)), getDir(assister(8))),
    [assister(9)] = task.goCmuRush(getPos(assister(9)), getDir(assister(9))),
    [assister(10)] = task.goCmuRush(getPos(assister(10)), getDir(assister(10))),
    [assister(11)] = task.goCmuRush(getPos(assister(11)), getDir(assister(11))),
    [assister(12)] = task.goCmuRush(getPos(assister(12)), getDir(assister(12))),
    [assister(13)] = task.goCmuRush(getPos(assister(13)), getDir(assister(13))),
    [assister(14)] = task.goCmuRush(getPos(assister(14)), getDir(assister(14))),
    [kicker] = getKickerTask(),
    [receiver] = task.goCmuRush(getPos(receiver), getDir(receiver)),
    match = ""
},

name = "TestNRobotPass",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}