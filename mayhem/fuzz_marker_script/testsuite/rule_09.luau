
    when("mode", above(0)):event({ label = "up" })
    when("mode", above(0)):verticalLine({ every = true })
    when("mode", changes()):verticalLine({ label = function(v, prev) return prev .. ">" .. v end })
    when("mode", changes()):event({ minGap = 3 })
  