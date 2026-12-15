
    local s = series("v")
    startMarker(s:at(1).t)
    closeMarker(s:at(3).t, {label="r", severity="warning"})
    createBandMarker(-0.5, 0.5, {label="band"})
  