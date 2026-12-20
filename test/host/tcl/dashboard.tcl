# The dashboard of examples/dashboard in the Tcl of DGX: the page of dashboard.json written as Tk writes its widgets, its
# chart made by the script with its values, and the code of dashboard.c beside it. test_tcl.c draws it and the page of
# the JSON, and holds them pixel to pixel.

set watts 1800      ;# the power, W: a slow wave made up here, as dashboard.c makes it
set rising 1
set volts 2300      ;# tenths of a volt
set today 0         ;# mWh of today
set voltage_level 0 ;# the levels under the numbers, in percent
set current_level 0
set today_level 0

proc percent {value least most} {
    expr {$value <= $least ? 0 : $value >= $most ? 100 : ($value - $least) * 100 / ($most - $least)}
}

column -pad 4 -gap 4 {
    row -look card -pad 6 -gap 6 -height 48% {
        column -width 30% {
            label -style small -text Power
            label .power -style mid -text --
            label -look unit -style small -text kW
        }
        chart .graph -rest -count 60 -mode sweep -series {{-name Power -kind line -area 1 -decimals 1}}
    }
    row -rest -gap 4 {
        column -look card -rest -pad 6 {
            label -style small -text Voltage
            label .voltage -style large -text --
            label -look unit -style small -text V
            box -rest
            progressbar -variable voltage_level -height 6
        }
        column -look card -rest -pad 6 {
            label -style small -text Current
            label .current -style large -text --
            label -look unit -style small -text A
            box -rest
            progressbar -variable current_level -height 6
        }
        column -look card -rest -pad 6 {
            label -style small -text Today
            label .today -style large -text --
            label -look unit -style small -text kWh
            box -rest
            progressbar -variable today_level -height 6
        }
    }
}

# every second: the next numbers, the levels, and the power of that second on the chart
while 1 {
    after next 1000
    incr watts [expr {$rising * 170}]
    if {$watts >= 4200} { set rising -1 } elseif {$watts <= 600} { set rising 1 }
    set volts [expr {2300 + $watts % 70 - 35}]
    incr today [expr {$watts * 1000 / 3600}]
    set amps [expr {$watts * 100 / $volts}]
    .power configure -text [format "%d.%02d" [expr {$watts / 1000}] [expr {$watts % 1000 / 10}]]
    .voltage configure -text [format "%d.%d" [expr {$volts / 10}] [expr {$volts % 10}]]
    .current configure -text [format "%d.%d" [expr {$amps / 10}] [expr {$amps % 10}]]
    .today configure -text [format "%d.%02d" [expr {$today / 1000000}] [expr {$today % 1000000 / 10000}]]
    set voltage_level [percent $volts 2100 2500]
    set current_level [percent $amps 0 200]
    set today_level [percent [expr {$today / 1000}] 0 10000]
    .graph push [list [expr {$watts / 100}]]
}
