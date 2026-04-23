cmake_minimum_required(VERSION 3.10)
project(Game2 VERSION 1.0)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# --- 新增内容开始 ---

# 1. 设置SDL2库的路径 (根据你的解压位置)
# 我们使用 CMAKE_SOURCE_DIR 变量，它指向项目根目录
set(SDL2_PATH "${CMAKE_SOURCE_DIR}/../extern/SDL2-2.32.10")
set(SDL2_TTF_PATH "${CMAKE_SOURCE_DIR}/../extern/SDL2_ttf-2.24.0")
set(SDL2IMAGE_PATH "${CMAKE_SOURCE_DIR}/../extern/SDL2_image-2.8.8")
set(SDL2_MIXER_PATH "${CMAKE_SOURCE_DIR}/../extern/SDL2_mixer-2.8.0")
set(MI_GUI_PATH "${CMAKE_SOURCE_DIR}/source/imgui-1.92.0")
set(GLAD_PATH "${CMAKE_SOURCE_DIR}/extern/glad")

# 2. 告诉CMake去哪里找头文件 (.h)
include_directories(${SDL2_PATH}/include)
include_directories(${MI_GUI_PATH})
include_directories(${MI_GUI_PATH}/backends)
include_directories(${GLAD_PATH}/include)
# 3. 告诉CMake去哪里找库文件 (.lib / .so)
# 64位系统通常是 x64
link_directories(${SDL2_PATH}/lib/x64)
find_package(assimp REQUIRED)
# --- 新增内容结束 ---
include_directories(${SDL2_TTF_PATH}/include)
link_directories(${SDL2_TTF_PATH}/lib/x64)

include_directories(${SDL2IMAGE_PATH}/include)
link_directories(${SDL2IMAGE_PATH}/lib/x64)

include_directories(${SDL2_MIXER_PATH}/include)
link_directories(${SDL2_MIXER_PATH}/lib/x64)

# GLM 数学库 (header-only，只需要包含头文件路径)
set(GLM_PATH "${CMAKE_SOURCE_DIR}/extern/glm/glm-1.0.2")
include_directories(${GLM_PATH})
include_directories(components)
include_directories(sys)
include_directories(Voxel)
include_directories(extern)
#stb
set(STB_PATH "${CMAKE_SOURCE_DIR}/extern/stb-master")
include_directories(${STB_PATH})

#包含组件文件夹
include_directories(components)
include_directories(${CMAKE_SOURCE_DIR})
#包含系统文件夹
include_directories(sys)

add_library(glad STATIC ${GLAD_PATH}/src/glad.c)
#包含migui
set(MIGUI_SOURCE ${MI_GUI_PATH}/imgui.cpp
 ${MI_GUI_PATH}/imgui_draw.cpp ${MI_GUI_PATH}/imgui_demo.cpp ${MI_GUI_PATH}/imgui_tables.cpp  ${MI_GUI_PATH}/imgui_widgets.cpp  ${MI_GUI_PATH}/backends/imgui_impl_sdl2.cpp
 ${MI_GUI_PATH}/backends/imgui_impl_sdlrenderer2.cpp ${MI_GUI_PATH}/backends/imgui_impl_opengl3.cpp)

add_executable(Game main.cpp game.cpp stb_image_impl.cpp ${MIGUI_SOURCE})
add_executable(test_texture test/texture.cpp ${MIGUI_SOURCE})
add_executable(test_3D test/3D.cpp ${MIGUI_SOURCE})
add_executable(test_light test/light.cpp ${MIGUI_SOURCE})
add_executable(model_demo test/model_demo.cpp ${MIGUI_SOURCE})
find_package(OpenGL REQUIRED)


# 4. 链接库到你的可执行文件
# SDL2main 帮助处理Windows上的 main 函数入口问题
# SDL2 是核心库
target_link_libraries(Game glad SDL2main SDL2  OpenGL::GL assimp::assimp)
target_link_libraries(test_texture glad SDL2main SDL2 OpenGL::GL)
target_link_libraries(test_3D glad SDL2main SDL2 OpenGL::GL)
target_link_libraries(test_light glad SDL2main SDL2 OpenGL::GL assimp::assimp)
target_link_libraries(model_demo glad SDL2main SDL2 OpenGL::GL assimp::assimp)

# --- Windows: 自动拷贝运行所需 DLL 到构建输出目录 ---
if (WIN32)
	# 允许用户通过 CMake Cache 覆盖这些路径
	set(MSYS2_ROOT "C:/msys64" CACHE PATH "MSYS2 root directory")
	set(SDL2_BIN "" CACHE PATH "Path to SDL2 bin containing SDL2.dll (optional)")
	# 你的仓库里已有 assimp Release 目录，默认指向它
	set(ASSIMP_BIN "${CMAKE_SOURCE_DIR}/extern/assimp/Release" CACHE PATH "Path to assimp DLLs (optional)")

	# MSYS2 UCRT64 运行时 DLL（当使用 MSYS2 ucrt64 的 g++ 编译时）
	set(_msys_ucrt_bin "${MSYS2_ROOT}/ucrt64/bin")
	set(_msys_dlls
			libstdc++-6.dll
			libgcc_s_seh-1.dll
			libwinpthread-1.dll
	)

	# 将拷贝逻辑封装为函数，便于多个可执行文件复用
	function(copy_runtime_dlls target_name)
		# 目标的输出目录（与可执行文件同目录）
		get_target_property(_out_dir ${target_name} RUNTIME_OUTPUT_DIRECTORY)
		if (NOT _out_dir)
			set(_out_dir $<TARGET_FILE_DIR:${target_name}>)
		endif()

		# 拷贝 MSYS2 运行时 DLL
		if (EXISTS "${_msys_ucrt_bin}")
			foreach(dll ${_msys_dlls})
				add_custom_command(TARGET ${target_name} POST_BUILD
					COMMAND ${CMAKE_COMMAND} -E copy_if_different
									"${_msys_ucrt_bin}/${dll}" "$<TARGET_FILE_DIR:${target_name}>/${dll}"
					COMMENT "Copy ${dll} to $<TARGET_FILE_DIR:${target_name}>"
				)
			endforeach()
		endif()

		# 拷贝 SDL2.dll（如果提供了 SDL2_BIN）
		if (SDL2_BIN AND EXISTS "${SDL2_BIN}/SDL2.dll")
			add_custom_command(TARGET ${target_name} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
								"${SDL2_BIN}/SDL2.dll" "$<TARGET_FILE_DIR:${target_name}>/SDL2.dll"
				COMMENT "Copy SDL2.dll to $<TARGET_FILE_DIR:${target_name}>"
			)
		endif()

		# 拷贝 assimp*.dll（如果提供了 ASSIMP_BIN）
		if (ASSIMP_BIN AND EXISTS "${ASSIMP_BIN}")
			file(GLOB _assimp_dlls "${ASSIMP_BIN}/assimp*.dll")
			foreach(adll ${_assimp_dlls})
				get_filename_component(_adll_name "${adll}" NAME)
				add_custom_command(TARGET ${target_name} POST_BUILD
					COMMAND ${CMAKE_COMMAND} -E copy_if_different
									"${adll}" "$<TARGET_FILE_DIR:${target_name}>/${_adll_name}"
					COMMENT "Copy ${_adll_name} to $<TARGET_FILE_DIR:${target_name}>"
				)
			endforeach()
		endif()
	endfunction()

	# 对所有可执行文件应用 DLL 拷贝
	copy_runtime_dlls(Game)
	copy_runtime_dlls(test_texture)
	copy_runtime_dlls(test_3D)
	copy_runtime_dlls(test_light)
	copy_runtime_dlls(model_demo)

	# 运行时资源拷贝：将 shader 目录复制到可执行文件目录，避免运行找不到着色器文件
	foreach(tgt IN ITEMS Game test_texture test_3D test_light model_demo)
		add_custom_command(TARGET ${tgt} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${tgt}>/shader"
			COMMAND ${CMAKE_COMMAND} -E copy_directory
							"${CMAKE_SOURCE_DIR}/shader" "$<TARGET_FILE_DIR:${tgt}>/shader"
			COMMENT "Copy shader directory to $<TARGET_FILE_DIR:${tgt}>/shader"
		)
	endforeach()

	add_custom_command(TARGET Game POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Game>/scenes"
		COMMAND ${CMAKE_COMMAND} -E copy_directory
						"${CMAKE_SOURCE_DIR}/scenes" "$<TARGET_FILE_DIR:Game>/scenes"
		COMMENT "Copy scenes directory to $<TARGET_FILE_DIR:Game>/scenes"
	)
endif()
