# reflect/CMakeLists.txt

set(SELF_LIB reflect)
set(SELF_SRCS
    init_reflect.cpp
    ReflectAppcx.cpp
    TypeDescr.cpp TypeDescrExtra.cpp TaggedRcptr.cpp
    Metatype.cpp
    NumericKind.cpp
    Ownership.cpp
    atomic/AtomicTdx.cpp
    atomic/StdAtomicTdx.cpp
    lockable/LockableTdx.cpp
    pointer/PointerTdx.cpp
    vector/VectorTdx.cpp
    map/MapTdx.cpp
    struct/StructTdx.cpp struct/StructMember.cpp
    enum/EnumTdx.cpp
    wrapper/WrapperTdx.cpp
    function/FunctionTdx.cpp)

xo_add_shared_library4(${SELF_LIB} ${PROJECT_NAME}Targets ${PROJECT_VERSION} 1 ${SELF_SRCS})
xo_dependency(${SELF_LIB} refcnt)
xo_dependency(${SELF_LIB} xo_ppsink)
xo_dependency(${SELF_LIB} xo_indentlog2)
xo_dependency(${SELF_LIB} xo_arena)
xo_headeronly_dependency(${SELF_LIB} subsys)

# end CMakeLists.txt
