cmake_minimum_required(VERSION 3.10)
project(ChessCpp CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# tìm kiếm thư viện SFML 3 và các thành phần cần thiết
find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)
# tạo file thực thi từ các file nguồn
add_executable(ChessCpp
    main.cpp
    ChessModel.cpp
    ChessAI.cpp
)
target_link_libraries(ChessCpp SFML::Graphics SFML::Window SFML::System)
find_package(Threads REQUIRED)
target_link_libraries(ChessCpp Threads::Threads)
add_custom_command(TARGET ChessCpp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/images $<TARGET_FILE_DIR:ChessCpp>/images
)
get_filename_component(SFML_PREFIX "${SFML_DIR}/../../.." ABSOLUTE)
if(EXISTS "${SFML_PREFIX}/bin")
    add_custom_command(TARGET ChessCpp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${SFML_PREFIX}/bin" $<TARGET_FILE_DIR:ChessCpp>
    )
endif()
if(EXISTS "${SFML_PREFIX}/debug/bin")
    add_custom_command(TARGET ChessCpp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${SFML_PREFIX}/debug/bin" $<TARGET_FILE_DIR:ChessCpp>
    )
endif()
