# build unittest reflect/utest

set(SELF_EXECUTABLE_NAME utest.reflect)
set(SELF_SOURCE_FILES
    reflect_utest_main.cpp
    StructReflector.test.cpp
    VectorTdx.test.cpp
    StructTdx.test.cpp
    FunctionTdx.test.cpp
    PointerTdx.test.cpp
    TypeDescr_pp.test.cpp
    ostream_baseline.test.cpp
    ShortName.test.cpp
    EnumReflector.test.cpp
    StdAtomic.test.cpp
    WrapperReflector.test.cpp
    Ownership.test.cpp
    Guard.test.cpp
    AdoptParent.test.cpp
    MapTdx.test.cpp
    ReferenceTdx.test.cpp
    NumericKind.test.cpp)

xo_add_utest_executable(${SELF_EXECUTABLE_NAME} ${SELF_SOURCE_FILES})
xo_self_dependency(${SELF_EXECUTABLE_NAME} reflect)
# UtestAppStart/UtestListener: shared utest main, see reflect_utest_main.cpp
xo_dependency(${SELF_EXECUTABLE_NAME} xo_testutil)
xo_external_target_dependency(${SELF_EXECUTABLE_NAME} Catch2 Catch2::Catch2)

# end CMakeLists.txt
