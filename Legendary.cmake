set(LEGENDARY_DIR "${CMAKE_BINARY_DIR}/legendary-cache" CACHE PATH "Verified Legendary downloads")
file(MAKE_DIRECTORY "${LEGENDARY_DIR}")
function(legendary_asset name url expected)
    set(path "${LEGENDARY_DIR}/${name}")
    if(NOT EXISTS "${path}")
        file(DOWNLOAD "${url}" "${path}" EXPECTED_HASH "SHA256=${expected}" TLS_VERIFY ON)
    endif()
    file(SHA256 "${path}" actual)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Unexpected Legendary SHA-256 for ${name}")
    endif()
endfunction()
legendary_asset(legendary.exe
    https://github.com/legendary-gl/legendary/releases/download/0.21.1/legendary_windows_x64.exe
    6be77857dc0a6dd33ea7442ce8b5291944ec6da53757f81ca95b57ce794baf5b)
legendary_asset(legendary-0.21.1-source.tar.gz
    https://github.com/legendary-gl/legendary/archive/refs/tags/0.21.1.tar.gz
    b78e6dc73d859a324b228ea28839d06fc0561c7143c3d0838e00cba992643f57)
set(LEGENDARY_FILES "${LEGENDARY_DIR}/legendary.exe" "${LEGENDARY_DIR}/legendary-0.21.1-source.tar.gz")
