add_executable(profiler main.cpp)
configure_object(profiler)
target_link_libraries(profiler PRIVATE
	"${ALE_LIB_DIR}/lib${ALE_LIB_NAME}.so")
