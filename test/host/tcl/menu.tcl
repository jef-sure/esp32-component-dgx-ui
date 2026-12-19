# The menu of examples/menu in the Tcl of DGX: the tiles of menu.json and the page Light of light.json, written as Tk
# writes its widgets and windows. The page is a toplevel: the tile Light opens it over the tiles, its < closes it.
# test_tcl.c draws it and the pages of the JSON, and holds them pixel to pixel.

set ceiling 1         ;# the switch Ceiling, 0 or 1
set ceiling_level 70  ;# the slider, 0 to 100 in steps of 5
set scene 1           ;# the radios: 0 Day, 1 Evening, 2 Night

toplevel .light {
    column {
        row -look bar -height 40 {
            button -look back -style title -text < -width 48 -height 40 -command {wm withdraw .light}
            label -style title -text Light -rest -stretch
        }
        column -rest -pad 12 -gap 6 {
            row -height 40 {
                label -text Ceiling -rest -stretch
                checkbutton -variable ceiling -width 80 -height 40
            }
            label -text Brightness -height 24
            scale -variable ceiling_level -to 100 -resolution 5 -width 100% -height 32
            box -rest
            row -gap 4 -height 40 {
                radiobutton -look choice -style centre -text Day -variable scene -value 0 -rest -height 40
                radiobutton -look choice -style centre -text Evening -variable scene -value 1 -rest -height 40
                radiobutton -look choice -style centre -text Night -variable scene -value 2 -rest -height 40
            }
        }
    }
}

# a tile, a composite of two widgets: its picture, a button that runs command, over its name
proc tile {name image {command {}}} {
    column -rest -gap 2 {
        button -look tile -image $image -rest -stretch -command $command
        label -style centre -text $name
    }
}

column -pad 8 -gap 8 {
    row -rest -gap 8 {
        tile Clock clock
        tile Light light {wm deiconify .light}
        tile Climate climate
    }
    row -rest -gap 8 {
        tile Music music
        tile Timer timer
        tile Settings settings
    }
}
