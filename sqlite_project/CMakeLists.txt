set(TEST_TARGET "SqliteTest")
set(SQLITE_DIR "${CMAKE_SOURCE_DIR}/thirdparty/sqlite")
set(SQLITE_SOURCES "${SQLITE_DIR}/sqlite3.c")
set(MY_OUTPUT_DIR "${CMAKE_BINARY_DIR}/${TEST_TARGET}/$<CONFIG>")

file(GLOB MY_SOURCES "*.cpp" "*.c")

add_executable(${TEST_TARGET} 
    ${MY_SOURCES}
    ${SQLITE_SOURCES}
)

target_include_directories(${TEST_TARGET} PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${SQLITE_DIR}
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(${TEST_TARGET} PRIVATE 
    ${OpenCV_LIBRARIES} 
#    openvino::runtime
)

# CMAKE_BINARY_DIR 通常是指你執行 cmake 指令的那個 build 資料夾
set_target_properties(${TEST_TARGET} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${MY_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${MY_OUTPUT_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${MY_OUTPUT_DIR}"
    VS_DEBUGGER_WORKING_DIRECTORY "${MY_OUTPUT_DIR}"
)