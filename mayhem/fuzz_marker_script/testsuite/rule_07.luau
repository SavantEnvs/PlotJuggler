
    when("v", below(1.0)):backgroundColor("green")
    when("v", between(1.0, 2.0)):backgroundColor("yellow", { label = "mid" })
    when("v", above(2.0)):backgroundColor("red")
    when("v", outside(1.0, 2.0)):backgroundColor("blue")
  