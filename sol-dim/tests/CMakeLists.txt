function(sd_add_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE sol_dim_core Qt6::Core Qt6::Test)
  target_compile_definitions(${name} PRIVATE
    SD_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  sd_warnings(${name})
  add_test(NAME ${name} COMMAND ${name})
endfunction()

sd_add_test(sol_dim_rules_tests test_rules.cpp Check.h)
sd_add_test(sol_dim_rects_tests test_rects.cpp Check.h)
sd_add_test(sol_dim_colors_tests test_colors.cpp Check.h)
sd_add_test(sol_dim_settings_tests test_settings.cpp Check.h)
sd_add_test(sol_dim_hotkeys_tests test_hotkeys.cpp Check.h)
sd_add_test(sol_dim_tracker_tests test_tracker.cpp TrackerAdvanced.h Check.h)
sd_add_test(sol_dim_redteam_tests test_redteam.cpp RedTeamCases.h
  RedTeamCases2.h RedTeamUtil.h Check.h)
sd_add_test(sol_dim_instance_tests test_instance.cpp Check.h)

add_executable(sol_dim_app_tests test_app.cpp AppFakes.h Check.h)
target_link_libraries(sol_dim_app_tests PRIVATE sol_dim_app sol_dim_ui
  sol_dim_platform sol_dim_core Qt6::Widgets Qt6::Gui Qt6::Test)
target_compile_definitions(sol_dim_app_tests PRIVATE
  SD_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
sd_warnings(sol_dim_app_tests)
add_test(NAME sol_dim_app_tests COMMAND sol_dim_app_tests)

add_executable(sol_dim_p1_app_tests test_p1_app.cpp AppFakes.h Check.h)
target_link_libraries(sol_dim_p1_app_tests PRIVATE sol_dim_app sol_dim_ui
  sol_dim_platform sol_dim_core Qt6::Widgets Qt6::Gui Qt6::Test)
target_compile_definitions(sol_dim_p1_app_tests PRIVATE
  SD_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
sd_warnings(sol_dim_p1_app_tests)
add_test(NAME sol_dim_p1_app_tests COMMAND sol_dim_p1_app_tests)

add_executable(sol_dim_smoke smoke.cpp SmokeShots.h)
target_link_libraries(sol_dim_smoke PRIVATE sol_dim_ui sol_dim_core
  Qt6::Widgets Qt6::Gui Qt6::Test)
target_compile_definitions(sol_dim_smoke PRIVATE
  SD_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
sd_warnings(sol_dim_smoke)
