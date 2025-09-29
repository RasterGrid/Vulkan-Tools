cmake_minimum_required(VERSION 3.7)

if (COMPILE_SAXPY_SHADERS)
    # Try to find glslang in system paths or in an SDK if the VULKAN_SDK env-var is set
    find_program(GLSLANG_VALIDATOR names glslang glslangValidator HINTS $ENV{GLSLANG_INSTALL_DIR} $ENV{VULKAN_SDK}/bin $ENV{VULKAN_SDK}/Bin)

    add_custom_command(COMMENT "Compiling saxpy compute shader"
                    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/saxpy.comp.inc
                    COMMAND ${GLSLANG_VALIDATOR} -V -x -o ${CMAKE_CURRENT_SOURCE_DIR}/saxpy.comp.inc
                            ${PROJECT_SOURCE_DIR}/saxpy/saxpy.comp
                    MAIN_DEPENDENCY ${PROJECT_SOURCE_DIR}/saxpy/saxpy.comp
                    DEPENDS ${PROJECT_SOURCE_DIR}/saxpy/saxpy.comp ${GLSLANG_VALIDATOR})
endif()

add_executable(vksaxpy
    saxpy.c
    ${PROJECT_SOURCE_DIR}/saxpy/saxpy.comp
    saxpy.comp.inc)

target_compile_features(vksaxpy PRIVATE c_std_11)

set_target_properties(vksaxpy PROPERTIES C_EXTENSIONS OFF)

include(CheckLibraryExists)
CHECK_LIBRARY_EXISTS(m sin "" HAVE_LIB_M)

target_link_libraries(vksaxpy
    PRIVATE
        Vulkan::Headers
        Vulkan::Loader
        $<$<BOOL:${HAVE_LIB_M}>:m>)

if (ANDROID)
    install(TARGETS vksaxpy DESTINATION ${CMAKE_INSTALL_LIBDIR})
elseif(APPLE)
    install(
        TARGETS vksaxpy
        # Install runtime dependencies like the Vulkan::Loader so the app is self-contained
        RUNTIME_DEPENDENCIES DESTINATION "saxpy/vksaxpy.app/Contents/Frameworks/"
        BUNDLE DESTINATION "saxpy"
    )
    set_target_properties(vksaxpy PROPERTIES
        INSTALL_RPATH @executable_path/../Frameworks
    )
else()
    install(TARGETS vksaxpy)
endif()