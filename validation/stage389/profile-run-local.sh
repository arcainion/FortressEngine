#!/bin/bash
cd /tmp/fe88/FortressEngine
v=validation/stage389
g++ -std=c++17 -O1 -DNDEBUG -DDF_BUILD -Iinclude tests/structural_closure_qualification.cpp -o /tmp/fe88/build/structural_closure_qualification_tests >$v/profile-build.log 2>&1
echo $? >$v/profile-build.exit
if [ "$(cat $v/profile-build.exit)" != 0 ]; then exit 1; fi
for args in '32 12 100' '64 16 500' '128 32 1000' 'egress'; do
 name=${args// /-}; timeout 180 /tmp/fe88/build/structural_closure_qualification_tests $args >$v/profile-$name.log 2>&1; echo $? >$v/profile-$name.exit
done
