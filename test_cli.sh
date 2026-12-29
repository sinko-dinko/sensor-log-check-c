#!/bin/sh
set -eu
app=${1:-./sensor-log-check}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
headrow='time_ms,adc,raw_mv,mean_mv,alarm'
pass() { "$app" "$1" >"$tmp/out" 2>"$tmp/err"; }
reject() {
    if "$app" "$1" >"$tmp/out" 2>"$tmp/err"; then
        printf 'Unerwartet gueltig: %s\n' "$2" >&2
        exit 1
    fi
    test ! -s "$tmp/out"
    grep -F "$2" "$tmp/err" >/dev/null
}
contains() { grep -Fx "$1" "$tmp/out" >/dev/null; }
pass voltwatch-demo.csv
contains 'Messzeilen: 26'
contains 'Alarmepisoden: 1'
contains 'Zeitspanne (ms): 2500'
printf '%s\r\n100,400,2000,2000,1\r\n200,400,2000,2000,1\r\n300,600,3000,3000,0\r\n400,400,2000,2000,1' "$headrow" >"$tmp/two"
pass "$tmp/two"
contains 'Alarmepisoden: 2'
contains 'Messzeilen mit Alarm: 3'
contains 'Geglaettet Mittel (mV): 2250.00'
printf '%s\n5,0,0,0,0\n' "$headrow" >"$tmp/single"
pass "$tmp/single"
contains 'Zeitspanne (ms): 0'
contains 'Alarmepisoden: 0'
: >"$tmp/empty"
reject "$tmp/empty" 'Zeile 1:'
printf '%s\n' "$headrow" >"$tmp/short"
reject "$tmp/short" 'Keine Messwerte.'
for row in '0,1,1,1' '0,1,1,1,1,1' '0,1,1,,1' '0,-1,1,1,1' '4294967296,1,1,1,1' '0,1024,1,1,1' '0,1,5001,1,1' '0,1,1,1,2' '0,1,1,1,1x'; do
    printf '%s\n%s\n' "$headrow" "$row" >"$tmp/bad"
    reject "$tmp/bad" 'Zeile 2:'
done
printf '%s\n1,0,0,0,0\n1,0,0,0,0\n' "$headrow" >"$tmp/time"
reject "$tmp/time" 'Zeile 3:'
printf '%s\n0,1,1,1,1\000x\n' "$headrow" >"$tmp/nul"
reject "$tmp/nul" 'Zeile 2:'
printf '%s\n%0129d\n' "$headrow" 1 >"$tmp/long"
reject "$tmp/long" 'Zeile 2:'
printf 'OK: Beispieldaten, Alarmepisoden, kurzer/ungueltiger Input und Zeilenenden.\n'
