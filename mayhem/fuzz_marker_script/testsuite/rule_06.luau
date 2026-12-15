
    local function modeColor(v)
      if v >= 1 then
        return { color = "Orange", label = "on" }
      end
    end
    when(series("mode")):backgroundColor(modeColor)
  