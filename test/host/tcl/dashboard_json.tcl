# The dashboard of examples/dashboard with its page as the builder writes it, dashboard.json, loaded by dgx-ui: the
# procedure dashboard, made from it by tools/dgx_ui_tcl_page.py into a file compiled before this one, takes up its
# labels and level bars; its chart is taken up here, its values given their places, sixty seconds, and what chart -id
# refuses is tried. The code is here, as dashboard.c is in C. test_tcl.c holds it to the page and the code of C, pixel
# to pixel.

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

dashboard
chart .graph -id graph -count 60 -mode sweep

# what chart -id refuses: a widget that is no chart, a chart taken up already or by another command, series beside -id
set refused 0
if {[catch {chart .bar -id voltage -count 60}]} { incr refused }
if {[catch {progressbar .other -id graph}]} { incr refused }
if {[catch {chart .again -id graph -count 60}]} { incr refused }
if {[catch {chart .series -id graph -count 60 -series {{-name Power}}}]} { incr refused }
if {[catch {.graph push {1 2}}]} { incr refused }
if {$refused != 5} { error "chart -id refused $refused of 5" }

# every second, as dashboard_tick of the page: the next numbers, the levels, and the power of that second on the chart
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
