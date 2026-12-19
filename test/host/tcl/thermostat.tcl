# The thermostat of examples/thermostat in the Tcl of DGX: the page of thermostat.json written as Tk writes its widgets,
# and the code of thermostat.c beside it. test_tcl.c draws it and the page of the JSON, and holds them pixel to pixel.
# Each text is made of its variable when the page is made, so a value set above shows at once.

set wanted 220   ;# tenths of a degree: the ring shows it, + and - change it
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

# + and -, at each click and again while held: the temperature wanted within 10 and 30 degrees
proc step {by} {
    global wanted
    set wanted [expr {min(300, max(100, $wanted + $by))}]
    .wanted configure -text [degrees $wanted]
}

row -pad 12 -gap 8 {
    column -width 58% {
        progressbar -look ring -variable wanted -from 100 -to 300 -column -rest -pad 27% {
            box -rest
            label -style small -text Room
            label .room -style mid -text [degrees $room]
            label -style small -text wanted
            label .wanted -look wanted -style centre -text [degrees $wanted]
            box -rest
        }
        label .state -style centre -text [heating]
    }
    column -rest -gap 8 {
        button -style key -text + -repeat -height 68 -command {step 5}
        button -style key -text - -repeat -height 68 -command {step -5}
        box -rest
        row -gap 4 -height 40 {
            label -text Heat -rest -stretch
            checkbutton -variable heat -width 72 -height 40
        }
    }
}

# every second: the room's temperature, and what the heating does
while 1 {
    .room configure -text [degrees $room]
    .state configure -text [heating]
    after next 1000
}
