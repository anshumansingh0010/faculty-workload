add_executable(test_smoke test_smoke.cpp)
target_link_libraries(test_smoke PRIVATE FacultyWorkloadCore Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME SmokeTests COMMAND test_smoke)

add_executable(test_security test_security.cpp)
target_link_libraries(test_security PRIVATE FacultyWorkloadCore Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME SecurityTests COMMAND test_security)

add_executable(test_migrations test_migrations.cpp)
target_link_libraries(test_migrations PRIVATE FacultyWorkloadCore Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME MigrationTests COMMAND test_migrations)

add_executable(test_workload test_workload.cpp)
target_link_libraries(test_workload PRIVATE FacultyWorkloadCore Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME WorkloadTests COMMAND test_workload)

add_executable(test_scheduler test_scheduler.cpp)
target_link_libraries(test_scheduler PRIVATE FacultyWorkloadCore Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME SchedulerTests COMMAND test_scheduler)

add_executable(test_csv_io test_csv_io.cpp)
target_link_libraries(test_csv_io PRIVATE FacultyWorkloadCore Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME CsvIoTests COMMAND test_csv_io)
