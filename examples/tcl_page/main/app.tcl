# The thermostat with its page drawn in the builder of pages, app.json, on its appearance look.json. The line app below
# loads the page and takes up each widget of an id by its name: the label .room, the label .wanted_text, the label
# .state. The values the page names, wanted and heat, are the variables of the same names here; its handler of the
# dial, wanted_changed, the procedure of that name, given the value as its last word.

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
    .wanted_text configure -text [degrees $value]
    .state configure -text [heating]
}

app
.wanted_text configure -text [degrees $wanted]

# every second: the room's temperature, and what the heating does
while 1 {
    .room configure -text [degrees $room]
    .state configure -text [heating]
    after next 1000
}
