# CMake generated Testfile for 
# Source directory: /home/claude/chordr
# Build directory: /home/claude/chordr/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[ChordEngine]=] "/home/claude/chordr/build/ChordPopTests_artefacts/Release/ChordPopTests")
set_tests_properties([=[ChordEngine]=] PROPERTIES  _BACKTRACE_TRIPLES "/home/claude/chordr/CMakeLists.txt;98;add_test;/home/claude/chordr/CMakeLists.txt;0;")
subdirs("JUCE")
