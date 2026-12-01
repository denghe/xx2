cmake_minimum_required(VERSION 4.0)

SET(GLFW_BUILD_DOCS OFF CACHE BOOL "GLFW_BUILD_DOCS" FORCE)
SET(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "GLFW_BUILD_EXAMPLES" FORCE)
SET(GLFW_BUILD_TESTS OFF CACHE BOOL "GLFW_BUILD_TESTS" FORCE)
SET(GLFW_INSTALL OFF CACHE BOOL "GLFW_INSTALL" FORCE)
add_subdirectory(glfw glfw)

SET(BUILD_TESTING OFF CACHE BOOL "BUILD_TESTING" FORCE)
SET(USE_MSVC_RUNTIME_LIBRARY_DLL OFF CACHE BOOL "USE_MSVC_RUNTIME_LIBRARY_DLL" FORCE)
SET(ZSTD_BUILD_PROGRAMS OFF CACHE BOOL "ZSTD_BUILD_PROGRAMS" FORCE)
SET(ZSTD_BUILD_SHARED OFF CACHE BOOL "ZSTD_BUILD_SHARED" FORCE)
SET(ZSTD_BUILD_TESTS OFF CACHE BOOL "ZSTD_BUILD_SHARED" FORCE)
SET(ZSTD_LEGACY_SUPPORT OFF CACHE BOOL "ZSTD_LEGACY_SUPPORT" FORCE)
SET(ZSTD_MULTITHREAD_SUPPORT_DEFAULT OFF CACHE BOOL "ZSTD_MULTITHREAD_SUPPORT_DEFAULT" FORCE)
SET(ZSTD_MULTITHREAD_SUPPORT OFF CACHE BOOL "ZSTD_MULTITHREAD_SUPPORT" FORCE)
add_subdirectory(zstd/build/cmake zstd)

#SET(BOX2D_AVX2 ON CACHE BOOL "BOX2D_AVX2" FORCE)
add_subdirectory(box2d box2d)

SET(ENKITS_BUILD_C_INTERFACE OFF CACHE BOOL "ENKITS_BUILD_C_INTERFACE" FORCE)
SET(ENKITS_BUILD_EXAMPLES OFF CACHE BOOL "ENKITS_BUILD_EXAMPLES" FORCE)
add_subdirectory(enkiTS enkiTS)

add_subdirectory(lmdb lmdb)

add_subdirectory(spine-runtimes-cpp-38 spine)

add_subdirectory(soloud soloud)

add_subdirectory(ogg ogg)

SET(OPUS_STATIC_RUNTIME ON CACHE BOOL "OPUS_STATIC_RUNTIME" FORCE)
add_subdirectory(opus opus)

SET(OP_DISABLE_DOCS ON CACHE BOOL "OP_DISABLE_DOCS" FORCE)
SET(OP_DISABLE_EXAMPLES ON CACHE BOOL "OP_DISABLE_EXAMPLES" FORCE)
SET(OP_DISABLE_HTTP ON CACHE BOOL "OP_DISABLE_HTTP" FORCE)
add_subdirectory(opusfile opusfile)

file(GLOB xx_sources
	include/*.h
	include/*.natvis
	src/xx.cpp
	deps/*.h
	deps/*.c
	deps/*.cpp
	stb/*.h
)
add_library(xx
    ${xx_sources}
)

if (WIN32)
	target_link_libraries(xx winmm)
endif()

source_group("" FILES ${xx_sources})
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${xx_sources})

target_include_directories(xx PUBLIC
#	glfw/include
	include
	deps
	stb
)
target_link_libraries(xx glfw)
target_link_libraries(xx libzstd_static)
target_link_libraries(xx lmdb)
target_link_libraries(xx spine)
target_link_libraries(xx box2d)
target_link_libraries(xx enkiTS)
target_link_libraries(xx soloud)
target_link_libraries(xx ogg)
target_link_libraries(xx opus)
target_link_libraries(xx opusfile)

if (APPLE)
	#target_sources(xx PRIVATE src/xx_ime_mac.cpp)
	find_library(AUDIOTOOLBOX_FRAMEWORK AudioToolbox)
	find_library(CARBON_FRAMEWORK Carbon)
	target_link_libraries(xx ${AUDIOTOOLBOX_FRAMEWORK} ${CARBON_FRAMEWORK})
endif()


if(MSVC)

	add_compile_definitions(UNICODE _UNICODE)
	add_compile_options("/utf-8")

	target_link_options(xx PRIVATE
		$<$<CONFIG:MinSizeRel>:/LTCG>
		$<$<CONFIG:Release>:/LTCG>
		$<$<CONFIG:RelWithDebInfo>:/LTCG>
	)

	target_compile_options(xx PRIVATE
		"$<$<CONFIG:MinSizeRel>:/GL>"
		"$<$<CONFIG:Release>:/GL>"
		"$<$<CONFIG:RelWithDebInfo>:/GL>"
	)

	target_link_options(xx PRIVATE
		$<$<CONFIG:Debug>:/NODEFAULTLIB:libcmtd.lib>
		$<$<CONFIG:MinSizeRel>:/NODEFAULTLIB:libcmt.lib>
		$<$<CONFIG:Release>:/NODEFAULTLIB:libcmt.lib>
		$<$<CONFIG:RelWithDebInfo>:/NODEFAULTLIB:libcmt.lib>
	)
	
	target_compile_definitions(xx PRIVATE
		"$<$<CONFIG:MinSizeRel>:_SECURE_SCL=0>"
		"$<$<CONFIG:MinSizeRel>:_HAS_ITERATOR_DEBUGGING=0>"
		"$<$<CONFIG:Release>:_SECURE_SCL=0>"
		"$<$<CONFIG:Release>:_HAS_ITERATOR_DEBUGGING=0>"
		"$<$<CONFIG:RelWithDebInfo>:_SECURE_SCL=0>"
		"$<$<CONFIG:RelWithDebInfo>:_HAS_ITERATOR_DEBUGGING=0>"
	)

	#add_compile_options($<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(xx PRIVATE
		$<$<PLATFORM_ID:Windows>:/fp:fast>
		$<$<PLATFORM_ID:Windows>:/std:c17>
		$<$<PLATFORM_ID:Windows>:/bigobj>
		$<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>
	)

	target_compile_options(xx PUBLIC
		$<$<PLATFORM_ID:Windows>:/Zc:preprocessor>
	)
	
	target_compile_options(glfw PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(libzstd_static PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(lmdb PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(spine PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(box2d PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(enkiTS PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(soloud PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(ogg PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(opus PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(opusfile PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	target_compile_options(opusurl PRIVATE $<$<PLATFORM_ID:Windows>:/MP${Biogears_BUILD_PARALLEL_LEVEL}>)
	
	#target_compile_options(xx PRIVATE $<$<PLATFORM_ID:Windows>:/arch:AVX2>)
	
else()
	
	target_compile_options(xx PRIVATE -Wno-invalid-offsetof)

endif()
