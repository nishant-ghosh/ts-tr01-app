#!/bin/bash
#
# Script for build application FW
#

source ./setup_env

echo "********************************************************************************************"
echo "Building Application FW for I-RAM ... "
echo "********************************************************************************************"

rm -rf ./build
mkdir build
cd build

echo "Building application for IRAM ... "
# current chip silicon ACAB version has CSP "tr01-c"
cmake -DCSP=umc55 -DCSP_VERSION=tr01-c ..

if [ $? -ne 0 ]
then
    echo "ERROR: cmake failed"
    exit -3
fi

make -j `nproc`

if [ $? != 0 ]; then
    echo "Application build FAILED !"
    exit -4
fi

echo "********************************************************************************************"
echo "Application build DONE"
echo "********************************************************************************************"


###################################################################################################
# Export the build files optionally
###################################################################################################

APP_DEST=""

# Parse arguments
while getopts "a:b:" opt
do
    case "$opt" in
        a) APP_DEST="$OPTARG";;
        *) ;;
    esac
done

if [ -n "$APP_DEST" ]
then
    echo "********************************************************************************************"
    echo "Exporting built application to: $APP_DEST"
    echo "********************************************************************************************"

    find ./app/ -name "*.hex32" -exec cp {} "$APP_DEST" \;
fi
