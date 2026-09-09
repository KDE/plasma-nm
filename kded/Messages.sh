#! /usr/bin/env bash
$EXTRACTRC $(find . -name "*.ui" -o -name "*.rc") >>rc.cpp
$XGETTEXT $(find . ../kdedqml -name "*.cpp" -o -name "*.qml") -o $podir/plasmanetworkmanagement-kded.pot
rm -f rc.cpp
