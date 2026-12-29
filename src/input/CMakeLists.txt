add_library(mageterm_input STATIC SymbolInputHelper.cpp LeftGestureInput.cpp CircleArea.cpp TriangleArea.cpp)
target_include_directories(mageterm_input PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(mageterm_input PUBLIC cxx_std_23)
