-- 修改这三个参数即可
local startPos = CGeoPoint:new_local(-5000, -3500)
local endPos = CGeoPoint:new_local(5000, -3500)
local STEP_DISTANCE = 800  -- 每次前移距离

-- 生成路径点
local function generatePath(start, finish, step)
    local path = {}
    local dirVec = (finish - start)
    local totalDist = dirVec:mod()
    local unitVec = dirVec / totalDist
    
    for i = 0, math.floor(totalDist / step) do
        table.insert(path, start + unitVec * (i * step))
    end
    table.insert(path, finish)
    return path
end

local pathPoints = generatePath(startPos, endPos, STEP_DISTANCE)

-- 为每个路径点生成状态
local playSpec = {
    firstState = "pos1",
    name = "TestSelfPassDebug",
    applicable = { exp = "a", a = true },
    attribute = "attack",
    timeout = 99999
}

for i = 1, #pathPoints do
    local nextIdx = i + 1
    if nextIdx > #pathPoints then nextIdx = 1 end
    
    playSpec["pos"..i] = {
        switch = function()
            if bufcnt(player.toPointDist("a", pathPoints[i]) < 100, 5) then
                return "pos"..nextIdx
            end
        end,
        a = task.goCmuRush(pathPoints[i], 0),
        match = "(a)"
    }
end

gPlayTable.CreatePlay(playSpec)