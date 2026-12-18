function SiuuuBack(task)
    local mguardNum = task.guardNum or 1
    local index = task.index or 1
    execute = function(runner)
        CRegisterRole(runner, "back")
        return CSiuuuBack(runner, mguardNum)
    end

    matchPos = function(runner)
        guardposV2:updateVision(vision, mguardNum)
        return guardposV2:backPos(index-1)
    end
    return execute, matchPos
end

gSkillTable.CreateSkill{
    name = "SiuuuBack",
    execute = function (self)
        print("This is in skill"..self.name)
    end
}
