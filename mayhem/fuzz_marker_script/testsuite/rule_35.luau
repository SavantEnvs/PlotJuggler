local function jump(v, t, prev) return prev ~= nil and math.abs(v - prev) > 2.5 end
when("v", jump):event({label="spike", every=true})