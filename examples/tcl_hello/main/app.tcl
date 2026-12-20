# A thermostat: a dial of the temperature wanted, the room's temperature inside it, under it what the heating does and
# the switch Heat. The whole program is this script; its looks and styles, dial, accent, small, mid, centre and text,
# are those of the appearance dgx-ui brings (looks/default_look.json).

set wanted 220   ;# tenths of a degree: the dial shows it, the finger and its - and + set it
set room 215     ;# the room's, from a sensor or from the net
set heat 1       ;# the switch Heat

# "21.5°" of tenths of a degree
proc degrees {tenths} {
    format "%s%d.%d°" [expr {$tenths < 0 ? "-" : ""}] [expr {abs($tenths) / 10}] [expr {abs($tenths) % 10}]
}

# what the heating does
proc heating {} {
    global room wanted heat
    expr {!$heat ? "Off" : $room < $wanted ? "Heating" : "Idle"}
}

# the dial moved: its value the last word
proc wanted_changed {value} {
    .wanted configure -text [degrees $value]
    .state configure -text [heating]
}

column -pad 12 -gap 8 {
    scale -look dial -variable wanted -from 100 -to 300 -resolution 5 -command wanted_changed -column -rest -pad 6 {
        box -rest
        label -style small -text Room
        label .room -style mid -text [degrees $room]
        label -style small -text wanted
        label .wanted -look accent -style centre -text [degrees $wanted]
        box -rest
    }
    row -gap 4 -height 40 {
        label .state -style text -text [heating] -rest -stretch
        label -text Heat -width 44 -stretch
        checkbutton -variable heat -width 72 -height 40
    }
}

# every second: the room's temperature, and what the heating does
while 1 {
    .room configure -text [degrees $room]
    .state configure -text [heating]
    after next 1000
}
