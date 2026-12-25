# What winfo tells of a widget: whether it is there, its place and size, whether it is shown, and of the finger. test_tcl.c lays the tree between the
# steps and reads each step's answers, a list in told.
row .top -pad 10 -gap 10 -width 100% -height 100% {
    label .name -text name -width 51 -height 20
    column .box -width 60 -height 30 {
        box -height 5
        label .inside -text in -width 40 -height 10
    }
}
toplevel .page {
    column { label .leaf -text leaf -width 70 -height 20 }
}
set told ""

proc shown {w} {
    return [winfo ismapped $w][winfo viewable $w]
}

proc tell {} {
    global told
    set told [list [winfo width .name] [winfo height .name] [winfo width .inside] [winfo width .leaf] [winfo width .page] \
        [winfo width .] [winfo height .] [shown .] [shown .name] [shown .inside] [shown .page] [shown .leaf] \
        [winfo x .name] [winfo y .name] [winfo x .box] [winfo y .inside] \
        [winfo pointerx .] [winfo pointery .name]]
}

tell
after 10
tell
.box configure -hidden
wm deiconify .page
after 10
tell
after 10
wm withdraw .page
set told [list [shown .page] [winfo exists .] [winfo exists .name] [winfo exists .inside] [winfo exists .none]]
destroy .box
lappend told [winfo exists .box] [winfo exists .inside] [catch {winfo width .inside} why] $why
