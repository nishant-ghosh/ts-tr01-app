set CURR_DIR `pwd`
cd $TS_REPO_ROOT/tb/fw

# Force remove current build
rm -rf build
mkdir build
mkdir build/Release
mkdir build/Debug

# Initialize Release build
echo ""
echo "*** Initializing Release build ***"
cd build/Release
cmake -DCMAKE_TOOLCHAIN_FILE=toolchain.cmake -S ../.. -DCMAKE_BUILD_TYPE=Release
cd ../..

# Initialze Debug build 
echo ""
echo "*** Initializing Debug build ***"
cd build/Debug
cmake -DCMAKE_TOOLCHAIN_FILE=toolchain.cmake -S ../.. -DCMAKE_BUILD_TYPE=Debug
cd ../..

cd $CURR_DIR
