// The editor and preset reader share the same bounds, types and member paths.
    PLATEAU_OPTION("plateaus", enabled, 0, 1, Boolean, "Extra plateaus", "", "Elevated terrain",
                   "Lift eligible combat rooms and grade their existing roads. Off also disables all extra high bridges. The original trestle, stairs and river crossings remain.")
    PLATEAU_OPTION("plateau_auto", automatic, 0, 1, Boolean, "Scale count with floor", "", "Elevated terrain",
                   "9–10 rooms allow one plateau, 11–12 allow two, 13–15 allow three. Allow one extra bridge below 13 rooms, two otherwise. Off uses both manual limits.")
    PLATEAU_OPTION("plateau_limit", limit, 0, 3, Integer, "Manual plateau limit", "rooms", "Elevated terrain",
                   "Maximum when automatic scaling is off. Zero leaves all ordinary rooms flat.")
    PLATEAU_OPTION("plateau_chance", chance, 0, 100, Integer, "Chance per plateau", "%", "Elevated terrain",
                   "Roll once per eligible slot. Zero skips the feature. At 100% a site still needs room for roads, residents and loot.")
    PLATEAU_OPTION("plateau_gap", gap, 0, 60, Integer, "Minimum separation", "units", "Elevated terrain",
                   "Clear distance between the bounds of two lifted clearings. Allow more space on larger floors.")
    PLATEAU_OPTION("plateau_height", height, 75, 110, Integer, "Plateau height", "%", "Elevated terrain",
                   "Scale only the added rises. Larger height differences may rule out steep bridges.")
    PLATEAU_OPTION("bridges", bridges, 0, 1, Boolean, "Extra high bridges", "", "High bridges",
                   "Requires Extra plateaus. Join suitable elevated combat rooms. Keep original high roads and fords.")
    PLATEAU_OPTION("bridge_limit", bridgeLimit, 0, 2, Integer, "Manual bridge limit", "bridges", "High bridges",
                   "Maximum extra crossings with automatic scaling off. Zero allows plateaus without extra bridges.")
    PLATEAU_OPTION("bridge_chance", bridgeChance, 0, 100, Integer, "Chance per bridge", "%", "High bridges",
                   "Roll per available slot after surveying safe spans. Never forces a bridge through an obstacle.")
    PLATEAU_OPTION("bridge_length", maxLength, 10, 95, Integer, "Maximum bridge length", "units", "High bridges",
                   "Limit the combined length of the wooden spans and their landing platforms.")
    PLATEAU_OPTION("bridge_slope", maxSlope, 0, 30, Integer, "Maximum bridge grade", "%", "High bridges",
                   "Maximum rise per 100 horizontal units. Zero permits only level decks.")
    PLATEAU_OPTION("bridge_a", allow[0], 0, 1, Boolean, "A · Offset", "", "Bridge designs",
                   "Offset approaches with braced ends. Only used when both elevation switches are enabled.")
    PLATEAU_OPTION("bridge_a_weight", weight[0], 0, 500, Integer, "Offset weight", "", "Bridge designs",
                   "Relative choice among feasible designs. Zero excludes this design. Equal weights give the available designs equal chances.")
    PLATEAU_OPTION("bridge_b", allow[1], 0, 1, Boolean, "B · Turning", "", "Bridge designs",
                   "Two runs meeting on a sandstone shoulder. Only used when both elevation switches are enabled.")
    PLATEAU_OPTION("bridge_b_weight", weight[1], 0, 500, Integer, "Turning weight", "", "Bridge designs",
                   "Relative choice among feasible designs. Zero excludes this design. Equal weights give the available designs equal chances.")
    PLATEAU_OPTION("bridge_c", allow[2], 0, 1, Boolean, "C · Long trestle", "", "Bridge designs",
                   "Long timber run crossing an existing lower road. Only used when both elevation switches are enabled.")
    PLATEAU_OPTION("bridge_c_weight", weight[2], 0, 500, Integer, "Long trestle weight", "", "Bridge designs",
                   "Relative choice among feasible designs. Zero excludes this design. Equal weights give the available designs equal chances.")
    PLATEAU_OPTION("bridge_d", allow[3], 0, 1, Boolean, "D · Short", "", "Bridge designs",
                   "Direct short crossing. Only used when both elevation switches are enabled.")
    PLATEAU_OPTION("bridge_d_weight", weight[3], 0, 500, Integer, "Short weight", "", "Bridge designs",
                   "Relative choice among feasible designs. Zero excludes this design. Equal weights give the available designs equal chances.")
    PLATEAU_OPTION("bridge_e", allow[4], 0, 1, Boolean, "E · Multi-span", "", "Bridge designs",
                   "Three runs using two separate rock seats. Only used when both elevation switches are enabled.")
    PLATEAU_OPTION("bridge_e_weight", weight[4], 0, 500, Integer, "Multi-span weight", "", "Bridge designs",
                   "Relative choice among feasible designs. Zero excludes this design. Equal weights give the available designs equal chances.")
