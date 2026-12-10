# sentencepiece 的 apt 包（0.2.0）没有提供 CMake config 文件，而且它的
# sentencepiece.pc 依赖缺失的 protobuf-lite.pc，pkg_check_modules 也找不到。
# 这里直接用 find_path / find_library 定位本机已安装的头文件和库，
# 并组装成一个 imported target，后续库直接链接 SentencePiece::sentencepiece。

find_path(SentencePiece_INCLUDE_DIR
  NAMES sentencepiece_processor.h
)

find_library(SentencePiece_LIBRARY
  NAMES sentencepiece
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(SentencePiece
  REQUIRED_VARS SentencePiece_INCLUDE_DIR SentencePiece_LIBRARY
)

# UNKNOWN IMPORTED：不关心 find_library 拿到的是 .so 还是 .a，
# 只把“头文件在哪、库文件在哪”告诉链接方。
if(SentencePiece_FOUND AND NOT TARGET SentencePiece::sentencepiece)
  add_library(SentencePiece::sentencepiece UNKNOWN IMPORTED)
  set_target_properties(SentencePiece::sentencepiece PROPERTIES
    IMPORTED_LOCATION "${SentencePiece_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${SentencePiece_INCLUDE_DIR}"
  )
endif()

# 缓存变量只用于查找，不需要出现在 cmake-gui 的普通选项里。
mark_as_advanced(SentencePiece_INCLUDE_DIR SentencePiece_LIBRARY)
