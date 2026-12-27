# The values of a chart's series given at once, chart values: a list, a vector the program lends and a part of its rows.
# test_tcl.c reads the values of the chart after each step, and told, how many calls were refused.
column -width 100% -height 100% {
    chart .shift -rest -count 4 -series {{-name One} {-name Two}}
    chart .sweep -rest -count 4 -mode sweep -series {{-name One}}
    chart .one -rest -count 1 -series {{-name One}}
}

# a list, {} where there is no value; then the newest at the right, the oldest gone
.shift values 0 {1 2 {} 4}
.shift push {5 50}
.sweep push 9
.sweep values 0 {10 20 30 40}
after 10

# whole again from the left, whatever was pushed; the elements of vectors: floats without their fractions, bytes, columns of rows
.shift values 0 &floats
.shift values 1 &bytes
.sweep values 0 &columns
.one values 0 &single
after 10

# refused, the values left as they were
set refused 0
foreach {series values} {0 {1 2 3} 0 {1 2 3 x} 2 {1 2 3 4} -1 {1 2 3 4} 0 &single 0 &colors 0 &nothing} {
    if {[catch {.shift values $series $values}]} { incr refused }
}
after 10

# a vector the script made
set wave [vector new float 4]
vector for $wave x {50.0 + 40.0 * $x}
.sweep values 0 $wave
set told $refused
