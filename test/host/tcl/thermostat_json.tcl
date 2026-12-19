# The thermostat of examples/thermostat with its page as the builder writes it, thermostat.json, loaded by dgx-ui:
# the procedure thermostat, made from it by tools/dgx_ui_tcl_page.py into a file compiled before this one, takes up its
# widgets of ids; the code is here, as
# thermostat.c is in C. test_tcl.c holds it to the page and the code of C, pixel to pixel.

set wanted 220   ;# tenths of a degree: the ring shows it, + and - change it
set room 215     ;# the room's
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

# + and - of the page: "on_event": "wanted_step" with "ctx" 5 and -5
proc wanted_step {by} {
    global wanted
    set wanted [expr {min(300, max(100, $wanted + $by))}]
    .wanted_text configure -text [degrees $wanted]
}

thermostat
.wanted_text configure -text [degrees $wanted]

# every second, as room_tick of the page: the room's temperature, and what the heating does
while 1 {
    .room configure -text [degrees $room]
    .state configure -text [heating]
    after next 1000
}
