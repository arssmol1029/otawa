configure_file (
	"${PROJECT_SOURCE_DIR}/python/config.in"
	"${PROJECT_SOURCE_DIR}/python/config.py"
)
install(CODE "
	execute_process(
		COMMAND \"${Python3_EXECUTABLE}\" setup.py install --prefix \"${CMAKE_INSTALL_PREFIX}\"
		WORKING_DIRECTORY \"${PROJECT_SOURCE_DIR}/python\"
	)
")


