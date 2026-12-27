# The thermostat of examples/thermostat in the Tcl of DGX: the page of thermostat.json written as Tk writes its widgets,
# and the code of thermostat.c beside it. test_tcl.c draws it and the page of the JSON, and holds them pixel to pixel.
# Each text is made of its variable when the page is made, so a value set above shows at once.

set wanted 220   ;# tenths of a degree: the dial shows it, the finger and its - and + set it
set room 215     ;# the room's, from a sensor or from the net
set on 1         ;# the switch On

# "21.5°" of tenths of a degree
proc degrees {tenths} {
    format "%s%d.%d°" [expr {$tenths < 0 ? "-" : ""}] [expr {abs($tenths) / 10}] [expr {abs($tenths) % 10}]
}

# what the thermostat does, in words and by the colour of the dial and of the temperature wanted
proc show_state {} {
    global room wanted on
    set does [expr {!$on || $room == $wanted ? "Idle" : $room < $wanted ? "Heating" : "Cooling"}]
    set look [expr {$does eq "Idle" ? "_idle" : $does eq "Cooling" ? "_cool" : ""}]
    .state configure -text [expr {$on ? $does : "Off"}]
    .dial configure -look dial$look
    .wanted configure -look wanted$look
}

# the switch turned
proc on_changed {args} {
    show_state
}

# the dial moved: its value the last word
proc wanted_changed {value} {
    .wanted configure -text [degrees $value]
    show_state
}

column -pad 12 -gap 8 {
    scale .dial -look dial -variable wanted -from 100 -to 300 -resolution 5 -command wanted_changed -column -rest -pad 6 {
        box -rest
        label -style small -text Room
        label .room -style mid -text [degrees $room]
        label -style small -text wanted
        label .wanted -look wanted -style centre -text [degrees $wanted]
        box -rest
    }
    row -gap 4 -height 40 {
        label .state -style text -text Heating -rest -stretch
        label -text On -width 44 -stretch
        checkbutton -variable on -command on_changed -width 72 -height 40
    }
}

# every second: the room's temperature, and what the thermostat does
while 1 {
    .room configure -text [degrees $room]
    show_state
    after next 1000
}
