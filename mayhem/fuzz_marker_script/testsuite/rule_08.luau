
    when("flag", isTrue()):backgroundColor("red", { minDuration = 2 })
    local other = series("flag")
    when("flag", function(v, t, prev, prev_t)
      return prev ~= nil and t - prev_t > 2e9 and other:atTime(t) == 1
    end):backgroundColor(nil, { severity = "error" })
  