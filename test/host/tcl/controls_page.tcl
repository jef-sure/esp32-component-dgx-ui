# The controls of examples/controls_page in the Tcl of DGX: the page of controls_page.json written as Tk writes its
# widgets, and the code of controls_page.c beside it. test_tcl.c draws it and the page of the JSON, and holds them pixel
# to pixel.

set light 1        ;# the switch Light, 0 or 1
set brightness 70  ;# the slider, 0 to 100 in steps of 5
set mode 1         ;# the radios: 0 Off, 1 Auto, 2 On
set minutes 15     ;# the timer, 1 to 120

proc light_changed {} {
    global light
    .status configure -text "the light is [expr {$light ? "on" : "off"}]"
}

# the slider, at every step the finger moves it: its value the last word
proc brightness_changed {value} {
    .brightness configure -text "$value %"
    .status configure -text "brightness $value %"
}

# - and +, at each click and again while held
proc timer_step {by} {
    global minutes
    set minutes [expr {min(120, max(1, $minutes + $by))}]
    .timer configure -text "$minutes min"
    .status configure -text "the timer: $minutes min"
}

proc mode_chosen {} {
    global mode
    .status configure -text "the mode: [lindex {Off Auto On} $mode]"
}

# a row with a text at its left, a composite: what stands at its right its caller puts in it by -in
proc labelled {path text height {gap 0}} {
    row $path -height $height -gap $gap {
        label -text $text -rest -stretch
    }
}

column -pad 12 -gap 4 {
    labelled .light_row Light 40
    checkbutton -in .light_row -variable light -width 80 -height 40 -command light_changed
    labelled .brightness_row Brightness 24
    label .brightness -in .brightness_row -style value -text "$brightness %" -stretch -width 80
    scale -variable brightness -to 100 -resolution 5 -width 100% -height 24 -command brightness_changed
    labelled .timer_row Timer 40 4
    button -in .timer_row -style key -text - -repeat -width 44 -height 40 -command {timer_step -1}
    label .timer -in .timer_row -style key -text "$minutes min" -width 72 -height 40
    button -in .timer_row -style key -text + -repeat -width 44 -height 40 -command {timer_step 1}
    row -height 40 -gap 4 {
        radiobutton -look choice -style key -text Off -variable mode -value 0 -rest -height 40 -command mode_chosen
        radiobutton -look choice -style key -text Auto -variable mode -value 1 -rest -height 40 -command mode_chosen
        radiobutton -look choice -style key -text On -variable mode -value 2 -rest -height 40 -command mode_chosen
    }
    box -rest
    label .status -look status -style small -text "touch a control"
}
