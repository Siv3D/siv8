# Maintainers only. Run "cmake -P WindowsDesktop/build-curl.cmake" on Windows.
cmake_minimum_required(VERSION 4.2)
if(NOT CMAKE_HOST_WIN32)
    message(FATAL_ERROR "The bundled x64 libcurl archives require Windows and MSVC.")
endif()

set(name "curl-8.24.0")
set(digest "fc2186817a3966cc99567da5d7284bcd5ed0538d654a634f666ebeeeebe4b174")
set(engine "${CMAKE_CURRENT_LIST_DIR}/../Siv3D")
set(output "${engine}/lib/Windows/curl")
set(headers "${engine}/src/ThirdParty-prebuilt/Windows/curl")
# MSBuild excludes TEMP from dependency tracking and warns with MSB8029.
string(RANDOM LENGTH 10 token)
set(work "${CMAKE_CURRENT_LIST_DIR}/Intermediate/curl-${token}")
file(MAKE_DIRECTORY "${work}")
message(STATUS "Building in ${work}")

if(DEFINED ARCHIVE)
    file(SHA256 "${ARCHIVE}" actual)
    if(NOT actual STREQUAL digest)
        message(FATAL_ERROR "Unexpected SHA-256 for ${ARCHIVE}: ${actual}")
    endif()
else()
    set(ARCHIVE "${work}/${name}.tar.xz")
    file(DOWNLOAD "https://curl.se/download/${name}.tar.xz" "${ARCHIVE}"
        EXPECTED_HASH "SHA256=${digest}" TLS_VERIFY ON SHOW_PROGRESS)
endif()

file(ARCHIVE_EXTRACT INPUT "${ARCHIVE}" DESTINATION "${work}")
set(source "${work}/${name}")
set(build "${work}/build")
set(disabled)
foreach(feature IN ITEMS
        DICT FILE FTP GOPHER IMAP IPFS LDAP MQTT POP3 RTSP SMTP TELNET TFTP WEBSOCKETS
        ALTSVC COOKIES DOH GETOPTIONS HEADERS_API HSTS MIME NETRC VERBOSE_STRINGS
        AWS DIGEST_AUTH KERBEROS_AUTH NEGOTIATE_AUTH)
    list(APPEND disabled "-DCURL_DISABLE_${feature}=ON")
endforeach()

# Keep Debug's /MTd ABI, but optimize both archives without /RTC, /Z7 or a PDB.
# Use relative object names in the archive index and in MSVC's object records.
file(TO_NATIVE_PATH "${build}/lib" object_root)
execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${source}" -B "${build}"
        -G "Visual Studio 18 2026" -A x64 -T v145
        -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DCURL_STATIC_CRT=ON
        -DSHARE_LIB_OBJECT=OFF "-DCMAKE_C_FLAGS_DEBUG=/O2 /Ob2 /DNDEBUG"
        "-DCMAKE_C_FLAGS_INIT=/experimental:deterministic \"/pathmap:${object_root}=.\""
        -DCMAKE_POLICY_DEFAULT_CMP0141=NEW -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=
        -DCMAKE_POLICY_DEFAULT_CMP0184=NEW -DCMAKE_MSVC_RUNTIME_CHECKS=
        -DCMAKE_DEBUG_POSTFIX=_d -DCURL_TARGET_WINDOWS_VERSION=0x0A00
        -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DBUILD_EXAMPLES=OFF
        -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF -DENABLE_CURL_MANUAL=OFF
        -DCURL_USE_SCHANNEL=ON -DCURL_USE_OPENSSL=OFF -DENABLE_THREADED_RESOLVER=ON
        -DCURL_USE_LIBPSL=OFF -DCURL_USE_LIBSSH2=OFF -DUSE_LIBIDN2=OFF -DUSE_NGHTTP2=OFF
        -DCURL_ZLIB=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF ${disabled}
    COMMAND_ERROR_IS_FATAL ANY)

foreach(config IN ITEMS Debug Release)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --build "${build}" --config "${config}" --target libcurl_static
        COMMAND_ERROR_IS_FATAL ANY)
endforeach()

# Publish the matched pair only after both configurations have built.
set(debug "${build}/lib/Debug/libcurl_d.lib")
set(release "${build}/lib/Release/libcurl.lib")
if(NOT EXISTS "${debug}" OR NOT EXISTS "${release}")
    message(FATAL_ERROR "Check libcurl output names under ${build}/lib.")
endif()
file(MAKE_DIRECTORY "${output}" "${headers}")
file(COPY "${debug}" "${release}" DESTINATION "${output}")
file(COPY_FILE "${source}/COPYING" "${output}/LICENSE" ONLY_IF_DIFFERENT)
file(GLOB public_headers "${source}/include/curl/*.h")
file(COPY ${public_headers} DESTINATION "${headers}")
file(REMOVE_RECURSE "${work}")
message(STATUS "Updated ${output} and ${headers}")
