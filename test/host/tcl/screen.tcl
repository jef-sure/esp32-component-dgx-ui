# The size of the screen in points of the page, by which a script chooses its page: test_tcl.c runs it on screens of
# several sizes and points, and reads what it was told.
set wide [winfo screenwidth .]
set high [winfo screenheight .]
set wide_mm [winfo screenmmwidth .]
set high_mm [winfo screenmmheight .]
if {$wide < $high} {
    column { label .upright -text upright }
} else {
    row { label .lying -text lying }
}
# a widget names the screen as well as . does; a path of none is an error
set by_widget [expr {$wide < $high ? [winfo screenwidth .upright] : [winfo screenwidth .lying]}]
set refused [catch {winfo screenwidth .none} why]
