
    local s = series("v")
    local JUMP = 0.8
    for i = 1, s:size() - 1 do
      local a = s:at(i - 1)
      local b = s:at(i)
      if math.abs(b.v - a.v) > JUMP then
        createPointMarker(b.t, b.v, {label="spike", severity="error"})
      end
    end
  