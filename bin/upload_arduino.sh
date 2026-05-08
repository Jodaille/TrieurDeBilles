#!/bin/bash

# Port par défaut
PORT="/dev/ttyUSB0"

# Gestion du paramètre optionnel
if [ $# -gt 0 ]; then
    case "$1" in
        0|USB0|usb0)
            PORT="/dev/ttyUSB0"
            ;;
        1|USB1|usb1)
            PORT="/dev/ttyUSB1"
            ;;
        *)
            # On accepte aussi un port complet en paramètre
            PORT="$1"
            ;;
    esac
fi

echo "Compilation ..."
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328old .

echo "Upload sur $PORT ..."
arduino-cli upload -p "$PORT" --fqbn arduino:avr:nano:cpu=atmega328old .

echo "Done !"