# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

FIND_PROGRAM(BLOOD_EXECUTABLE blood HINTS "$ENV{HOME}/.blood/bin" REQUIRED)

# Builds the package gemrb.cabi and links it into the target.
# The generated gemrb_blood.h goes to the build root, which is an include directory.
FUNCTION(LINK_BLOOD target)
	SET(BLOOD_LIB "${CMAKE_BINARY_DIR}/libgemrb_blood.a")
	SET(BLOOD_HEADER "${CMAKE_BINARY_DIR}/gemrb_blood.h")
	FILE(GLOB_RECURSE BLOOD_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/blood/*.blood" "${CMAKE_SOURCE_DIR}/blood/*.c")

	ADD_CUSTOM_COMMAND(
		OUTPUT "${BLOOD_LIB}" "${BLOOD_HEADER}"
		COMMAND "${BLOOD_EXECUTABLE}" build gemrb.cabi --emit staticlib --emit-header "${BLOOD_HEADER}" -o "${BLOOD_LIB}"
		DEPENDS ${BLOOD_SOURCES} "${CMAKE_SOURCE_DIR}/workspace.blood"
		WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
		COMMENT "Building the Blood modules"
		VERBATIM
	)
	# public, because RNG.h depends on it and everything that uses the target compiles that header
	TARGET_COMPILE_DEFINITIONS(${target} PUBLIC USE_BLOOD)
	TARGET_SOURCES(${target} PRIVATE "${BLOOD_HEADER}")

	IF(STATIC_LINK)
		TARGET_LINK_LIBRARIES(${target} "${BLOOD_LIB}")
	ELSE()
		# Not TARGET_LINK_LIBRARIES: its plain signature would also link a second copy
		# of the Blood runtime into everything that uses the target.
		SET_PROPERTY(TARGET ${target} APPEND PROPERTY LINK_LIBRARIES "${BLOOD_LIB}")
		# Only the tests of the bridge call this function, so ask the linker to keep it.
		# shortcut: GNU ld and lld only, macOS needs a leading underscore when it gets USE_BLOOD
		SET_PROPERTY(TARGET ${target} APPEND PROPERTY LINK_OPTIONS "LINKER:--undefined=gemrb_blood_abi_version")
	ENDIF()
ENDFUNCTION()
