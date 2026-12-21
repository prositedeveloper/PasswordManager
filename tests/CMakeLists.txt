find_package(Qt6 REQUIRED COMPONENTS Test)
get_filename_component(QT_ROOT_DIR "${Qt6_DIR}/../../.." ABSOLUTE)
if(WIN32)
    set(QT_PLUGIN_DIR "${QT_ROOT_DIR}/plugins")
    set(QT_SQLITE_PLUGIN "${QT_PLUGIN_DIR}/sqldrivers/qsqlite.dll")
else()
    set(QT_PLUGIN_DIR "${QT_ROOT_DIR}/${CMAKE_LIBRARY_ARCHITECTURE}/qt6/plugins")
    set(QT_SQLITE_PLUGIN "${QT_PLUGIN_DIR}/sqldrivers/libqsqlite.so")
endif()

add_executable(CryptoServiceTest CryptoServiceTest.cpp ../src/core/CryptoService.cpp)
set_target_properties(CryptoServiceTest PROPERTIES WIN32_EXECUTABLE OFF)
target_include_directories(CryptoServiceTest PRIVATE ../src ../src/core ../src/models)
target_link_libraries(CryptoServiceTest PRIVATE Qt6::Core Qt6::Test)
add_test(NAME CryptoServiceTest COMMAND CryptoServiceTest)

add_executable(PasswordStrengthWidgetTest
    PasswordStrengthWidgetTest.cpp
    ../src/widgets/PasswordStrengthWidget.cpp
)
set_target_properties(PasswordStrengthWidgetTest PROPERTIES WIN32_EXECUTABLE OFF)
target_include_directories(PasswordStrengthWidgetTest PRIVATE ../src ../src/widgets ../src/models)
target_link_libraries(PasswordStrengthWidgetTest PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
add_test(NAME PasswordStrengthWidgetTest COMMAND PasswordStrengthWidgetTest)
set_tests_properties(PasswordStrengthWidgetTest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(PasswordModelTest PasswordModelTest.cpp ../src/models/PasswordModel.cpp)
set_target_properties(PasswordModelTest PROPERTIES WIN32_EXECUTABLE OFF)
target_include_directories(PasswordModelTest PRIVATE ../src ../src/models)
target_link_libraries(PasswordModelTest PRIVATE Qt6::Core Qt6::Test)
add_test(NAME PasswordModelTest COMMAND PasswordModelTest)

add_executable(PasswordRepositoryTest PasswordRepositoryTest.cpp ../src/storage/PasswordRepository.cpp)
set_target_properties(PasswordRepositoryTest PROPERTIES WIN32_EXECUTABLE OFF)
target_include_directories(PasswordRepositoryTest PRIVATE ../src ../src/storage ../src/models)
target_link_libraries(PasswordRepositoryTest PRIVATE Qt6::Core Qt6::Sql Qt6::Test)
add_test(NAME PasswordRepositoryTest COMMAND PasswordRepositoryTest)
set_tests_properties(PasswordRepositoryTest PROPERTIES
    ENVIRONMENT "QT_PLUGIN_PATH=${QT_PLUGIN_DIR}"
)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/sqldrivers")
file(COPY "${QT_SQLITE_PLUGIN}"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/sqldrivers")
