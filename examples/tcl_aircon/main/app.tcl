# The panel of a split air conditioner of the brand TCL, and of those made on its board: a dial of the temperature
# wanted, 16 to 31 °C, over it the room's, and four tiles, the mode, the preset, the fan and the swing of its louvres,
# each touched to take its next value. The dial has the colour of the mode. The panel stands in place of the Wi-Fi
# module of the air conditioner and speaks to it by a UART; what its own remote sets, the panel shows. Until an air
# conditioner has answered, the panel plays one, and says Demo over the dial.

set tx 22        ;# the pins of the UART, those of the connector CN1 of the CYD: to RX of the air conditioner
set rx 27        ;# from its TX, of 5 V: through a divider

set wanted 24    ;# °C: the dial shows it, the finger and its - and + set it
set room 240     ;# the room's, tenths of a degree
set mode 0       ;# what each tile shows, the place of its value in the lists below
set preset 0
set fan 0
set swing 0
set sends 0      ;# how many times more the state is to be sent, unless the air conditioner shows it has it
set linked 0     ;# an air conditioner has answered
set missed 0     ;# the polls in a row it has not

# the values of each tile: a name, an icon of Material Symbols, those the CMakeLists names, and the codes of the
# protocol. A mode: its dial, its code in a command, in a status
set modes {{Off \uf8c7 dial_off 0 0} {Auto \ue863 dial_auto 8 5} {Cool \uf166 dial_cool 3 1} {Heat \uf16a dial_heat 1 4}
           {Dry \ue798 dial_dry 2 3} {Fan \uf168 dial_fan 7 2}}
# a fan: its bits of byte 8 and of byte 10 in a command, its code in a status; Quiet and Turbo have bits of their own
set fans {{Auto 0 0 0x80} {Quiet 0x80 0 -1} {"Speed 1" 0 1 0x90} {"Speed 2" 0 6 0xc0} {"Speed 3" 0 3 0xa0}
          {"Speed 4" 0 7 0xd0} {"Speed 5" 0 5 0xb0} {Turbo 0x40 0 -1}}
set presets {{None \ue429} {Eco \uea35} {Sleep \ue51c} {Comfort \ueb4c}}
set swings {{Off \uf154} {Vertical \ue8d5} {Horizontal \ue8d4} {Both \ue89f}}

# ---- the protocol: 9600 baud, a packet begins with 0xBB and ends with the exclusive or of its bytes ----

proc xor {bytes} {
    set sum 0
    foreach byte $bytes { set sum [expr {$sum ^ $byte}] }
    return $sum
}

# the command of 38 bytes that sets the whole state
proc command_packet {} {
    global wanted modes mode preset fans fan swing
    lassign [lindex $fans $fan] name fan8 fan10
    set code [lindex $modes $mode 3]
    # 0x20 a beep, 0x40 the display of the air conditioner lit, 0x04 it is on, 0x80 the preset Eco
    set byte7 [expr {0x20 | ($mode ? 0x44 : 0) | ($preset == 1 ? 0x80 : 0)}]
    set byte8 [expr {$code | $fan8 | ($preset == 3 ? 0x10 : 0)}]
    set byte10 [expr {$fan10 | ($swing & 1 ? 0x38 : 0)}]
    set byte11 [expr {$swing & 2 ? 0x08 : 0}]
    set sleep [expr {$preset == 2}]
    set bytes [list 0xbb 0 1 3 0x20 3 1 $byte7 $byte8 [expr {31 - $wanted}] $byte10 $byte11 0 1 0 0 0 0 0 $sleep\
                    0 0 0 0 0 0 0 0 0 0 0 0 8 8 0 0 0]
    binary format c* [list {*}$bytes [xor $bytes]]
}

# the status asked for: its bytes, or an empty list when none came whole
proc ask_status {} {
    line flush
    line write [binary format H* bb000104020100bd]
    set bytes {}
    binary scan [line read 68 -timeout 300] cu* bytes
    set start [lsearch $bytes 187]
    if {$start < 0} { return {} }
    set bytes [lrange $bytes $start end]
    if {[llength $bytes] < 5} { return {} }
    set size [expr {[lindex $bytes 4] + 6}] ;# 61, 65 or 68 by the model
    if {$size ni {61 65 68} || [llength $bytes] < $size} { return {} }
    set bytes [lrange $bytes 0 [expr {$size - 1}]]
    expr {[xor $bytes] ? {} : $bytes}
}

# the place in a list of values of the one whose field is a code; none has it: 0
proc place {values field code} {
    set at 0
    foreach value $values {
        if {[lindex $value $field] == $code} { return $at }
        incr at
    }
    return 0
}

# the room's temperature of a status, tenths of a degree: it is sent in 374ths of a degree Fahrenheit
proc room_of {bytes} {
    expr {((([lindex $bytes 17] << 8) | [lindex $bytes 18]) * 1000 / 374 - 32000 + 90) / 180}
}

# the state a status tells: the mode, the temperature wanted, the preset, the fan and the swing. One that is off tells
# no more than that and the temperature: the rest stays as it was chosen
proc state_of {bytes} {
    global modes fans preset fan swing
    set byte7 [lindex $bytes 7]
    set byte8 [lindex $bytes 8]
    set wanted [expr {($byte8 & 0x0f) + 16}]
    if {!($byte7 & 0x10)} { return [list 0 $wanted $preset $fan $swing] }
    set now_mode [place $modes 4 [expr {$byte7 & 0x0f}]]
    if {!$now_mode} { set now_mode 1 }
    set now_preset [expr {$byte7 & 0x40 ? 1 : [lindex $bytes 9] & 4 ? 3 : [lindex $bytes 19] & 1 ? 2 : 0}]
    set now_fan [expr {[lindex $bytes 33] & 0x80 ? 1 : $byte7 & 0x80 ? 7 : [place $fans 3 [expr {$byte8 & 0xf0}]]}]
    set louvres [lindex $bytes 10]
    list $now_mode $wanted $now_preset $now_fan [expr {($louvres & 0x40 ? 1 : 0) | ($louvres & 0x20 ? 2 : 0)}]
}

# one talk with the air conditioner: a command when one is due, then its status
proc talk {} {
    global sends linked missed room mode wanted preset fan swing
    if {$sends > 0} {
        incr sends -1
        line write [command_packet]
        after 200
    }
    set bytes [ask_status]
    if {![llength $bytes]} {
        if {$linked && [incr missed] == 3} { .about configure -text "No answer" }
        return
    }
    set linked 1
    set missed 0
    .about configure -text "Room temperature"
    set room [room_of $bytes]
    set state [state_of $bytes]
    # a status that does not yet have what was sent, or what the finger has set meanwhile, waits for the next command;
    # after the last the air conditioner is right, as one that refuses a mode
    if {$state eq [list $mode $wanted $preset $fan $swing]} {
        set sends 0
    } elseif {$sends == 0} {
        lassign $state mode wanted preset fan swing
        show
    }
}

# ---- the page ----

# "24.0 °C" of tenths of a degree
proc degrees {tenths} {
    format "%s%d.%d °C" [expr {$tenths < 0 ? "-" : ""}] [expr {abs($tenths) / 10}] [expr {abs($tenths) % 10}]
}

# "24°" for the middle of the dial: an en space, as wide as the sign of degrees, before the digits keeps them in the middle
proc large_degrees {value} {
    return \u2002$value°
}

# the state on the dial and on the tiles
proc show {} {
    global wanted modes mode presets preset fans fan swings swing
    lassign [lindex $modes $mode] name icon dial
    .mode configure -text $name
    .mode_icon configure -text $icon
    .state configure -text $name
    .dial configure -look $dial
    .wanted configure -text [large_degrees $wanted]
    .preset configure -text [lindex $presets $preset 0]
    .preset_icon configure -text [lindex $presets $preset 1]
    .fan configure -text [lindex $fans $fan 0]
    .swing configure -text [lindex $swings $swing 0]
    .swing_icon configure -text [lindex $swings $swing 1]
}

# a tile touched: the next value of its variable, after the last the first again
proc next_value {name} {
    global sends
    upvar #0 $name value ${name}s values
    set value [expr {($value + 1) % [llength $values]}]
    set sends 3
    show
}

# the dial moved: its value the last word
proc wanted_changed {value} {
    global sends
    set sends 3
    .wanted configure -text [large_degrees $value]
}

# where the dial and the tiles stand: on a screen that stands the tiles two by two under the dial, on one that lies in a
# column at its right
if {[winfo screenwidth .] < [winfo screenheight .]} {
    column -pad 8 -gap 6 {
        column .main -rest -stretch
        row .upper -gap 6 -height 52 -stretch
        row .lower -gap 6 -height 52 -stretch
    }
} else {
    row -pad 8 -gap 8 {
        column .main -rest -stretch
        column -width 118 -stretch -gap 6 {
            column .upper -rest -stretch -gap 6
            column .lower -rest -stretch -gap 6
        }
    }
}

label .about -in .main -look dim -style small -text "Demo" -width 100%
label .room -in .main -style text -text [degrees $room] -width 100%
scale .dial -in .main -look dial_off -variable wanted -from 16 -to 31 -resolution 1 -command wanted_changed -column -rest -width 100% {
    box -rest
    label .state -look dim -style state
    label .wanted -style large -text [large_degrees $wanted]
    box -width 10 -height 4% ;# the texts so far above - and +: the digits near the middle of the ring
}

# a tile: three buttons of one face, its icon, its name and its value, which do the same
row -in .upper -look tile -rest -stretch -pad 4 {
    button .mode_icon -look tile_value -style icon -text \uf8c7 -width 30 -stretch -command {next_value mode}
    column -rest -stretch {
        button -look tile_name -style name -text Mode -rest -width 100% -command {next_value mode}
        button .mode -look tile_value -style value -rest -width 100% -command {next_value mode}
    }
}
row -in .upper -look tile -rest -stretch -pad 4 {
    button .preset_icon -look tile_value -style icon -text \ue429 -width 30 -stretch -command {next_value preset}
    column -rest -stretch {
        button -look tile_name -style name -text Preset -rest -width 100% -command {next_value preset}
        button .preset -look tile_value -style value -rest -width 100% -command {next_value preset}
    }
}
row -in .lower -look tile -rest -stretch -pad 4 {
    button -look tile_value -style icon -text \uf168 -width 30 -stretch -command {next_value fan}
    column -rest -stretch {
        button -look tile_name -style name -text Fan -rest -width 100% -command {next_value fan}
        button .fan -look tile_value -style value -rest -width 100% -command {next_value fan}
    }
}
row -in .lower -look tile -rest -stretch -pad 4 {
    button .swing_icon -look tile_value -style icon -text \uf154 -width 30 -stretch -command {next_value swing}
    column -rest -stretch {
        button -look tile_name -style name -text Swing -rest -width 100% -command {next_value swing}
        button .swing -look tile_value -style value -rest -width 100% -command {next_value swing}
    }
}
show

# ---- twice a second: a command at once, a status every 5 seconds; the room of the demo played ----

set wired 1
if {[catch {uart create line -port 1 -tx $tx -rx $rx -baud 9600} problem]} {
    puts "no UART on the pins $tx and $rx, the demo alone: $problem"
    set wired 0
}
set turn 0
while 1 {
    if {$wired && ($sends > 0 || $turn % 10 == 0)} { talk }
    incr turn
    if {!$linked} {
        set aim [expr {$mode == 0 || $mode == 5 ? 240 : $wanted * 10}] ;# off, or the fan alone: back to 24°
        if {($mode == 3 && $aim < $room) || ($mode in {2 4} && $aim > $room)} { set aim $room }
        incr room [expr {$aim > $room ? 1 : $aim < $room ? -1 : 0}]
    }
    .room configure -text [degrees $room]
    after next 500
}
