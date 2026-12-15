
    local s = series("sine")
    local p = bandPower(s, 0.5, 1.5)
    if p > 0 then createMarker(0, p, {label="vibration"}) end
  