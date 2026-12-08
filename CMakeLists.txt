cmake_minimum_required(VERSION 3.31.6)
project(
    AstralWebServer
    VERSION 1.0
    DESCRIPTION "Premature prematurity is the prema prema root root."
    LANGUAGES C
)

#set_property(TARGET PROPERTY C_STANDARD)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(server)

set_property(TARGET server PROPERTY C_STANDARD 23)

target_sources(server
    PRIVATE
        src/astral_mime.c
        src/astral_error.c
        src/socket_helper.c
        src/http_helper.c
        src/https_helper.c
        src/astral_server.c
        src/job_queue.c
        src/http_header_parser.c
        src/http_header_factory.c
        src/application.c
        src/astral_resource.c
    PRIVATE
        FILE_SET HEADERS
        BASE_DIRS include
        FILES
            include/astral_global.h
            include/astral_error.h
            include/http_helper.h
            include/https_helper.h
            include/socket_helper.h
            include/astral_mime.h
            include/astral_server.h
            include/http_global.h
            include/http_header_factory.h
            include/http_header_parser.h
            include/astral_resource.h
)

find_package(OpenSSL REQUIRED)
target_link_libraries(server PRIVATE OpenSSL::SSL)

#add_executable(tester)

#target_sources(tester
#    PRIVATE
#        src/io_helper.c
#        src/http_helper.c
#    PRIVATE
#        FILE_SET HEADERS
#        BASE_DIRS include
#        FILES
#            include/io_helper.h
#            include/http_helper.c
#)

#file(COPY html DESTINATION .)