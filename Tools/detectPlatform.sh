#!/bin/bash
#
# Shell script to determine if this is running
# on an RPI.
#
# Returns 0 if this is an Rpi, 1 otherwise.
#
###############################################

model=""
model_ret=1

function determine_model () {
  #echo Called determine_model
  local file=/sys/firmware/devicetree/base/model

  if [ -f $file ]; then
    model=$(tr -d '\0' < $file)  # as `cat`, but avoid warning 'ignored null byte in input'
    model_ret=$?
  fi
}


#
# Determine if current platform has a VideoCore IV.
#
# This will be used to determine if shared lib bcm_host should be included.
#
function determine_vc4 () {
  # NOTE: works on newer distros only for now.
  determine_model

  local exit_val=1

  if [ $model_ret -eq 0 ]; then
    if [[ $model == *"Pi 3"* ]]; then
      exit_val=0
    fi

    if [ $exit_val -eq 0 ]; then
      echo Has vc4
    else
      echo No vc4
    fi

    exit $exit_val
  fi
}

#
# Determine if this is running on a Raspberry Pi.
#
function determine_pi () {
  
  #
  # This works for newer distro's on Pi
  #
  determine_model
  
  if [ $model_ret -eq 0 ]; then
    platform=$(echo $model | grep -q "^Raspberry Pi")
    local ret=$?
    if [ $ret -eq 0 ]; then
      echo Platform: $model
      exit 0
    fi
  fi
  
  
  #
  # This should work for older distro's on Pi's.
  # 
  # TODO: Check. Previous appears to work across the board, this might still be relevant
  #       for 32-bit distros.
  #
  # Detect if this is a VideoCore. This should be sufficient for detecting Pi,
  # since it is the only thing to date(!) using this particular chip version.
  #
  # There are several model numbers possible, but they should all start with BCM2.
  #
  
  # Prefix of allowed model numbers
  local modelPrefix=BCM2
  
  local model=$(cat /proc/cpuinfo | grep Hardware | grep $modelPrefix)
  local ret=$?
  if [ $ret -eq 0 ]
  then
    echo This is a Pi platform
    exit 0
  else  
    echo This is not a Pi platform
    exit 1
  fi
}

#################################################
# Main
#################################################

#echo Args: $# $@

# Current implementation assumes only 1 flag as param, except for -h
if [[ $@ == *"-h"* ]]; then

  cat << EOF
Detect Raspberry Pi platform

usage:
 -p  : (default) Return 0 (true) if this platform is a Pi, 1 (false) otherwise
 -vc4: Return 0 (true) if current platform has a VideoCore IV, 1 (false) otherwise

EOF

else if [ $# -eq 0 ] || [[ $@ == *"-p"* ]]; then
  determine_pi
else if [[ $@ == *"-vc4"* ]]; then
  determine_vc4
fi; fi; fi


