module(..., package.seeall)

-- combines of tasks

function FETCH(pos)
  local fetchFinish = false
  return {
    task = function()
      local dist = (ball.pos() - pos):mod()
      if dist > 150 then
        fetchFinish = false
      end
      if dist < 100 or fetchFinish == true then
        fetchFinish = true
        newpos = ball.pos() + Utils.Polar2Vector(250,math.pi)
        return task.goCmuRush(newpos,0)
      else
        return task.fetchBall(pos,_,true)
      end
    end,
    finish = function()
      return fetchFinish
    end,
  }
end