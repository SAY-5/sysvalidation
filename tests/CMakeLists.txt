find_package(Threads REQUIRED)

add_executable(test_race test_race.cpp)
target_link_libraries(test_race PRIVATE svf Threads::Threads)
add_test(NAME race COMMAND test_race)

add_executable(test_leak test_leak.cpp)
target_link_libraries(test_leak PRIVATE svf)
add_test(NAME leak COMMAND test_leak)

add_executable(test_report test_report.cpp)
target_link_libraries(test_report PRIVATE svf)
add_test(NAME report COMMAND test_report)
