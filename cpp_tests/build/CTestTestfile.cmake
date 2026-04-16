# CMake generated Testfile for 
# Source directory: D:/work/Projects/GenomicStreamEngine/genomic_stream_engine/cpp_tests
# Build directory: D:/work/Projects/GenomicStreamEngine/genomic_stream_engine/cpp_tests/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[GenomicEngineTests]=] "D:/work/Projects/GenomicStreamEngine/genomic_stream_engine/cpp_tests/build/genomic_tests.exe")
set_tests_properties([=[GenomicEngineTests]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/work/Projects/GenomicStreamEngine/genomic_stream_engine/cpp_tests/CMakeLists.txt;47;add_test;D:/work/Projects/GenomicStreamEngine/genomic_stream_engine/cpp_tests/CMakeLists.txt;0;")
subdirs("_deps/catch2-build")
