#!/bin/bash
sudo ldconfig

if [ "$1" == "debug" ]; then
    make debug
else
    make run
fi
