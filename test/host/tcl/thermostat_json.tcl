# The thermostat of examples/thermostat with its page as the builder writes it, thermostat.json, loaded by dgx-ui:
# the procedure thermostat, made from it by tools/dgx_ui_tcl_page.py into a file compiled before this one, takes up its
# widgets of ids; the code is here, as
# thermostat.c is in C. test_tcl.c holds it to the page and the code of C, pixel to pixel.

set wanted 220   ;# tenths of a degree: the ring shows it, + and - change it
set room 215     ;# the room's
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
    .wanted_text configure -look wanted$look
}

# the switch turned
proc on_changed {args} {
    show_state
}

# the dial of the page moved: "on_event": "wanted_changed", its value the last word
proc wanted_changed {value} {
    .wanted_text configure -text [degrees $value]
    show_state
}

thermostat
.wanted_text configure -text [degrees $wanted]

# every second, as room_tick of the page: the room's temperature, and what the thermostat does
while 1 {
    .room configure -text [degrees $room]
    show_state
    after next 1000
}
