# Scales and progressbars whose numbers are fractions, or past the 32767 of a widget's range, beside fractions.json, the
# same page in whole tenths and percent: test_tcl.c holds the two pixel to pixel, and touches both.

set wanted 21.5     ;# the slider and the dial, 16 to 31 by 0.5
set room 23.5       ;# the ring, 16 to 31
set outside 18.7    ;# the mark on the dial
set part 0.45       ;# a bar, 0 to 1
set bytes 450000    ;# a bar, 0 to 1000000
set wrong 0         ;# how many things are not as they should be
set tenths_now 0    ;# what the page of whole tenths has after a touch, written by test_tcl.c
set moves 0         ;# how many times -command ran

proc expect {what found wanted} {
    if {$found ne $wanted} {
        puts "$what: \"$found\", not \"$wanted\""
        incr ::wrong
    }
}

proc moved {value} {
    global wanted tenths_now moves
    incr moves
    expect "the value of -command" $value [expr {$tenths_now / 10.0}]
    expect "the variable at -command" $wanted $value
}

column -pad 8 -gap 8 {
    scale .slider -variable wanted -from 16 -to 31 -resolution 0.5 -width 100% -height 24 -command moved
    progressbar -variable part -to 1 -height 6
    progressbar .bytes -variable bytes -to 1000000 -height 6
    row -rest -gap 8 {
        scale .dial -look dial_units -variable wanted -mark outside -from 16 -to 31 -resolution 0.5 -command moved -rest -stretch
        progressbar .ring -look ring_units -variable room -mark wanted -from 16 -to 31 -rest -stretch
    }
}

# no variable was written for being shown
expect wanted $wanted 21.5
expect room $room 23.5
expect part $part 0.45
expect get [.dial get] 21.5

# set: on the nearest step, within the range, the shortest decimal
foreach {asked held} {25.3 25.5 40 31.0 -3 16.0 21.5 21.5} {
    .dial set $asked
    expect "set $asked" $wanted $held
}

# steps of a hundredth far from zero, and of a tenth: no digits of a float's error; whole numbers stay whole
toplevel .others {
    column {
        scale .pressure -variable pressure -from 980 -to 1050 -resolution 0.01
        scale .tenths -variable tenths -from 16 -to 31 -resolution 0.1
        scale .large -variable large -from 0 -to 100000 -resolution 10
        scale .whole -variable whole_wanted -from 16 -to 31
        progressbar .half -variable half -from 0.5 -to 2
    }
}
expect "a variable with no value" "$pressure $tenths $large $whole_wanted $half" "980.0 16.0 0 16 0.5"
set at 98000
while {$at <= 105000} {
    .pressure set [expr {$at / 100.0}]
    expect "a hundredth" $pressure [expr {$at / 100.0}]
    incr at 37
}
for {set at 160} {$at <= 310} {incr at} {
    .tenths set [expr {$at / 10.0}]
    expect "a tenth" $tenths [expr {$at / 10.0}]
}
.large set 70004
expect large $large 70000

# a fraction on a scale of whole numbers: shown at the nearest, the variable left as it is
set whole_wanted 23.4
expect "the whole scale" "[.whole get] $whole_wanted" "23 23.4"

# too many steps: refused in words, the scale left as it was
expect "too many steps" [catch {.pressure configure -resolution 0.001} problem] 1
expect "their words" $problem "more than 32767 steps of 0.001 from 980.0 to 1050.0: give a larger -resolution"
.pressure set 1000.25
expect "the scale after them" "[.pressure get] $pressure" "1000.25 1000.25"
.pressure configure -to 1040
.pressure set 1045
expect "its range after them" $pressure 1040.0

# a value between two steps written by the script: the nearest shown, the variable left as it is
set tenths 22.97
expect "between two steps" "[.tenths get] $tenths" "23.0 22.97"

# the range changed while it lives: the same value on another scale, and whole numbers again
.tenths set 21
.tenths configure -from 0 -to 50 -resolution 0.25
expect "a new range" "[.tenths get] $tenths" "21.0 21.0"
.tenths configure -resolution 1
expect "whole again" [.tenths get] 21
destroy .others

# widgets of a page of JSON taken up: their range is the page's, their variable a fraction
set level 23.4
set turned 21.5
toplevel .taken {
    column {
        page {{"dgx-ui": 1, "name": "taken", "tree": {"kind": "box", "flags": ["column"], "children": [
            {"kind": "own", "id": "level", "look": "level", "value": "at", "min": 16, "max": 31, "want": [0, 6]},
            {"kind": "slider", "id": "turned", "value": "at", "min": 16, "max": 31, "want": [0, 24]}]}}} at {level turned}
    }
}
progressbar .level -id level -variable level
scale .turned -id turned -variable turned -resolution 0.5
expect "taken up" "$level $turned [.turned get]" "23.4 21.5 21.5"
.turned set 30.6
expect "taken up and set" $turned 30.5
destroy .taken

# a mark: a widget whose look draws no ring refuses it, and leaves no path behind; a variable of no number is left alone,
# and takes the least of the first widget that has it as its -variable
expect "a slider's mark" [catch {scale .plain -mark outside} problem] 1
expect "its words" $problem "-mark is a dot on a ring: the look of this widget draws none"
expect "a ring made a bar" [catch {.ring configure -look level} problem] 1
expect "its words then" $problem "-mark is a dot on a ring: the look of this widget draws none"
expect "a bar's mark" [catch {.bytes configure -mark outside} problem] 1
toplevel .marks {
    column {
        scale .marked -look dial_units -mark reading -from 5 -to 9
        expect "no reading yet" [info exists reading] 0
        scale .reading -look dial_units -variable reading -from 5 -to 9
        page {{"dgx-ui": 1, "name": "marked", "tree": {"kind": "own", "id": "kept", "look": "ring_units", "value": "at", "mark": "mark_at", "min": 16, "max": 31}}} {at mark_at} kept
    }
}
expect "a reading" $reading 5
progressbar .kept -id kept -variable level -mark reading
.kept configure -mark outside
.marked configure -mark level
destroy .marks
expect "the variables after them" "$reading $level $outside" "5 23.4 18.7"

# the mark moved by the script alone, past the end, no number for a while, back: test_tcl.c does the same to its page
after 3000 {set outside 25.3}
after 3100 {set outside 99}
after 3200 {set outside {}}
after 3300 {set outside 16.1}

# a look of bands given while they live: the other's, then their own again
.dial configure -look ring_units
.dial configure -look dial_units
