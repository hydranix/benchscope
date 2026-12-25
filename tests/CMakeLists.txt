find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_smoke tst_smoke.cpp)
target_include_directories(tst_smoke PRIVATE ${CMAKE_BINARY_DIR}/src)
target_link_libraries(tst_smoke PRIVATE Qt6::Test)
add_test(NAME smoke COMMAND tst_smoke)

foreach(name adjustments annotations capture deviceinfo devicemonitor focus video viewtransform)
    qt_add_executable(tst_${name} tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE Qt6::Test benchscope_core)
    add_test(NAME ${name} COMMAND tst_${name})
    # The tests need no display, so they also pass over SSH and in a package build.
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()
