#!/bin/bash

[ -z "${1}" ] && exit 1

resName="${1}"
varName="${2}"

xxd -i -n ${varName} "./resources/${resName}" ./${varName}.c 

exit 0
