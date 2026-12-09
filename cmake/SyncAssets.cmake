file(GLOB_RECURSE assets LIST_DIRECTORIES false
    RELATIVE "${ASSETS_SOURCE}" "${ASSETS_SOURCE}/*")

foreach(asset IN LISTS assets)
    get_filename_component(directory "${ASSETS_DESTINATION}/${asset}" DIRECTORY)
    file(MAKE_DIRECTORY "${directory}")
    file(COPY_FILE "${ASSETS_SOURCE}/${asset}" "${ASSETS_DESTINATION}/${asset}" ONLY_IF_DIFFERENT)
endforeach()
