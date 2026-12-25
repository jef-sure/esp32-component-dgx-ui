# The size of the screen in points of the page, by which a script chooses its page: test_tcl.c runs it on screens of
# several sizes and points, and reads what it was told.
set wide [winfo screenwidth]
set high [winfo screenheight]
if {$wide < $high} {
    column { label .upright -text upright }
} else {
    row { label .lying -text lying }
}
