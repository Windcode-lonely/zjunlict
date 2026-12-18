function ZHelper(task)
    local menemy = task.num or -1
    execute = function(runner)
        if type(task.num) == "function" then
            menemy = task.num()
        elseif task.num ~= nil then
            menemy = task.num
        else
            menemy = -1
        end
        return CZHelper(runner, menemy)
    end

    matchPos = function()
        return ball.pos()
    end

    return execute, matchPos
end

gSkillTable.CreateSkill{
    name = "ZHelper",
    execute = function (self)
        print("This is in skill"..self.name)
    end
}
