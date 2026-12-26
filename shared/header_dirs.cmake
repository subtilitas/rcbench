# rcbench_header_dirs(<variable> <folder>)
#
# Sets <variable> to the include folders of the headers below <folder>, as
# absolute paths: the folder itself, then each folder below it with a *.h or
# *.def file, in the order of the paths.  The folder's own include/ is left
# out: it holds a module's public headers, which are asked for by its name.
#
# A header moves to a subfolder, or a new subfolder appears, without an edit
# of a CMake file: the build compares the list at each start and configures
# again when it differs.  tools/module_sources.py, header_dirs(), reads the
# same folders for the tools.
function(rcbench_header_dirs variable folder)
    get_filename_component(folder "${folder}" ABSOLUTE)
    # ESP-IDF reads a component's CMakeLists.txt in script mode first, for
    # its requirements; CMake refuses CONFIGURE_DEPENDS there.
    set(watch CONFIGURE_DEPENDS)
    if(CMAKE_SCRIPT_MODE_FILE)
        set(watch "")
    endif()
    file(GLOB_RECURSE headers LIST_DIRECTORIES false ${watch}
         "${folder}/*.h" "${folder}/*.def")
    set(dirs "${folder}")
    foreach(header IN LISTS headers)
        string(FIND "${header}" "${folder}/include/" at)
        if(NOT at EQUAL 0)
            get_filename_component(dir "${header}" DIRECTORY)
            list(APPEND dirs "${dir}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES dirs)
    set(${variable} "${dirs}" PARENT_SCOPE)
endfunction()
