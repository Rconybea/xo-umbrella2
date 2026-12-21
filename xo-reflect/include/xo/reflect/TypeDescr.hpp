/* @file TypeDescr.hpp */

#pragma once

#include "TypeDescrExtra.hpp"
#include "NumericKind.hpp"
#include <xo/ppsink/Prettifier.hpp>
#include <xo/ppsink/PpSink.hpp>
#include <xo/cxxutil/demangle.hpp>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string_view>
#include <typeinfo>
#include <unordered_map>
#include <vector>

namespace xo {
    using xo::pp::PpSink;

    namespace reflect {
        class TaggedPtr;  /* see [reflect/TaggedPtr.hpp] */

        /* A reflected type is a type for which we keep information around at runtime
         * Assign reflected types unique (within an executable) ids,
         * allocating consecutively, starting from 1.
         * Reserve 0 as a sentinel
         */
        class TypeId {
        public:
            /* allocate a new TypeId value.
             * promise:
             * - retval.id() > 0
             */
            static TypeId allocate() { return TypeId(s_next_id++); }

            std::uint32_t id() const { return id_; }

        private:
            explicit TypeId(std::uint32_t id) : id_{id} {}

        private:
            static std::uint32_t s_next_id;

            /* unique index# for this type.
             * 0 reserved for sentinel
             */
            std::uint32_t id_ = 0;
        }; /*TypeId*/

        /* runtime description of a struct/class instance variable */
        class StructMember;

        class TypeDescrBase;

        using TypeDescr = TypeDescrBase const *;
        using TypeDescrW = TypeDescrBase *;

        /* convenience wrapper for a std::type_info pointer.
         * works properly with pybind11,  since python doens't encounter
         * native type_info pointer,  it won't try to delete it.
         */
        class TypeInfoRef {
        public:
            explicit TypeInfoRef(std::type_info const * tinfo) : tinfo_{tinfo} {}
            TypeInfoRef(TypeInfoRef const & x) = default;

            /* use:
             *   TypeInfoRef tinfo = TypeInfoRef::make<T>();
             */
            template<typename T>
            TypeInfoRef make() { return TypeInfoRef(&typeid(T)); }

            std::size_t hash_code() const { return this->tinfo_->hash_code(); }
            char const * impl_name() const { return this->tinfo_->name(); }

            static bool is_equal(TypeInfoRef x, TypeInfoRef y) noexcept {
                if (x.hash_code() != y.hash_code())
                    return false;

                return ::strcmp(x.impl_name(), y.impl_name()) == 0;
            } /*is_equal*/

        private:
            /* native type_info object for encapsulated type */
            std::type_info const * tinfo_ = nullptr;
        }; /*TypeInfoRef*/

        namespace detail {
            struct Invoker {
                /** report size of target type (according to sizeof()).
                 *  Zero for void
                 **/
                virtual uint32_t size() const = 0;
                /** report what kind of number the target type is, if any.
                 *  With size(), this gives the representational predicates
                 *  (TypeDescrBase::is_i64() and friends)
                 **/
                virtual NumericKind numeric_kind() const = 0;
                /** invoke destructor for target type at address @p addr **/
                virtual void dtor(void * addr) const = 0;
            };

            /** Auxiliary template for capturing destructor for type T,
             *  if it has one.
             *
             *  Example
             *    T * p = new T(...);
             *    InvokerAux<T>::dtor(p);
             **/
            template <typename T>
            struct InvokerAux : public Invoker {
                virtual uint32_t size() const override {
                    return sizeof(T);
                }

                virtual NumericKind numeric_kind() const override {
                    return numeric_kind_of<T>();
                }

                virtual void dtor(void * addr) const override {
                    T * obj = reinterpret_cast<T *>(addr);

                    obj->~T();
                }
            };

            /** no sizeof(), no dtor for void **/
            template<>
            struct InvokerAux<void> : public Invoker {
                virtual uint32_t size() const override { return 0; }
                virtual NumericKind numeric_kind() const override {
                    return NumericKind::nk_not_numeric;
                }
                virtual void dtor(void *) const override {}
            };

            /** no sizeof(), no dtor for function types **/
            template <typename Ret, typename... Args>
            struct InvokerAux<Ret(Args...)> : public Invoker {
                virtual uint32_t size() const override { return 0; }
                virtual NumericKind numeric_kind() const override {
                    return NumericKind::nk_not_numeric;
                }
                virtual void dtor(void *) const override {}
            };

            /** no sizeof(), no dtor for references: not objects
             *  (.xo-backlog/std-function-reflection/spec.md, 1b)
             **/
            template <typename T>
            struct InvokerAux<T &> : public Invoker {
                virtual uint32_t size() const override { return 0; }
                virtual NumericKind numeric_kind() const override {
                    return NumericKind::nk_not_numeric;
                }
                virtual void dtor(void *) const override {}
            };

            template <typename T>
            struct InvokerAux<T &&> : public Invoker {
                virtual uint32_t size() const override { return 0; }
                virtual NumericKind numeric_kind() const override {
                    return NumericKind::nk_not_numeric;
                }
                virtual void dtor(void *) const override {}
            };
        } /*namespace detail*/
    } /*namespace reflect*/
} /*namespace xo*/

namespace std {
    template <> struct hash<xo::reflect::TypeInfoRef> {
      std::size_t operator()(xo::reflect::TypeInfoRef x) const noexcept { return x.hash_code(); }
    };
} /*namespace std*/

namespace xo {
    namespace reflect {
        inline bool operator==(TypeInfoRef x, TypeInfoRef y) { return TypeInfoRef::is_equal(x, y); }
        inline bool operator!=(TypeInfoRef x, TypeInfoRef y) { return !TypeInfoRef::is_equal(x, y); }

#ifdef NOT_IN_USE
        namespace detail {
            class HashTypeInfoRef {
            public:
                std::size_t operator()(TypeInfoRef x) const noexcept { return x.hash_code(); }
            }; /*HashTypeInfoRef*/

            class EqualTypeInfoRef {
            public:
                bool operator()(TypeInfoRef x, TypeInfoRef y) const noexcept { return TypeInfoRef::is_equal(x, y); }
            }; /*EqualTypeInfoRef*/
        } /*namespace detail*/
#endif

        /* hashable contents of a FunctionTdx instance (without requiring decl of TypeDescrExtra),
         * for unique-ification of function types.  The representation is
         * part of the key: R (*)(A..) and std::function<R (A..)> are two C++
         * types, so two entries (.xo-backlog/xo-reflect/issues/09)
         */
        class FunctionTdxInfo {
        public:
            FunctionTdxInfo() = default;
            FunctionTdxInfo(TypeDescr retval_td,
                            const std::vector<TypeDescr> & arg_td_v,
                            bool is_noexcept,
                            FunctionRepr repr = FunctionRepr::pointer)
                : retval_td_{retval_td},
                  arg_td_v_{arg_td_v},
                  is_noexcept_{is_noexcept},
                  repr_{repr}
                {}

            /** compare two FunctionTdxInfo objects for equality
             **/
            inline bool operator==(const FunctionTdxInfo & other) const noexcept {
                if (retval_td_ != other.retval_td_)
                    return false;
                if (arg_td_v_.size() != other.arg_td_v_.size())
                    return false;

                for (std::size_t i = 0, n = arg_td_v_.size(); i < n; ++i) {
                    if (arg_td_v_[i] != other.arg_td_v_[i])
                        return false;
                }

                if (is_noexcept_ != other.is_noexcept_)
                    return false;

                if (repr_ != other.repr_)
                    return false;

                return true;
            }

            /** construct canonical description for this type
             *  will be like
             *    Retval(*)(Arg1,..,Argn)                (pointer)
             *    std::function<Retval (Arg1,..,Argn)>    (std_function)
             **/
            std::string make_canonical_name() const;

        public:
            /** function return value **/
            TypeDescr retval_td_ = nullptr;
            /** function arguments,  in positional order **/
            std::vector<TypeDescr> arg_td_v_;
            /** true iff function promises never to throw **/
            bool is_noexcept_ = false;
            /** function pointer or std::function **/
            FunctionRepr repr_ = FunctionRepr::pointer;
        }; /*FunctionTdxInfo*/

        class TypeDescrExtra;

        /* run-time description for a native c++ type */
        class TypeDescrBase {
        public:
            /* type-description objects for a type T is unique,
             *  --> can always use its address
             */
            TypeDescrBase(TypeDescrBase const & x) = delete;

            /* test whether a type has been reflected.
             * introducing this for unit testing
             */
            static bool is_reflected(std::type_info const * tinfo) {
                return (s_native_type_table_map.find(TypeInfoRef(tinfo))
                        != s_native_type_table_map.end());
            } /*is_reflected*/

            /* NOTE:
             *   implementation here will be defeated if std::type_info
             *   objects violate ODR.   This occurs with clang + 2-level namespaces,
             *   so important to linke with --flat_namespace defined.
             *   See FAQ
             *     [Build Issues|Q2 - dynamic_cast<Foo<*>> fails]
             */
            static TypeDescrW require(const std::type_info * tinfo,
                                      const std::string & canonical_name,
                                      detail::Invoker * invoker,
                                      std::unique_ptr<TypeDescrExtra> tdextra);

            /** Create type-description for function from input ingredients. **/
            static TypeDescrW require_by_fn_info(const FunctionTdxInfo & fn_info);

            /** lookup type by canonical name **/
            static TypeDescr lookup_by_name(const std::string & canonical_name);

            /** the short name for a type with canonical name @p canonical_name,
             *  for display -- see .short_name
             **/
            static std::string make_short_name(std::string_view canonical_name);

            /** print table of reflected types to @p sink **/
            static void print_reflected_types(PpSink & sink);
#ifdef NOT_YET
            /** print table of function types to @p sink **/
            static void print_function_types(PpSink & sink);
#endif

            TypeId id() const { return id_; }
            const std::type_info * native_typeinfo() const { return native_typeinfo_; }
            const std::string & canonical_name() const { return canonical_name_; }
            std::string_view short_name() const { return short_name_; }
            /** report allocation size of target type according to sizeof(T) where well-defined.
             *  0 for void and function types.
             **/
            uint32_t size() const { return invoker_->size(); }
            bool complete_flag() const { return complete_flag_; }
            TypeDescrExtra * tdextra() const { return tdextra_.get(); }
            Metatype metatype() const { return tdextra_->metatype(); }

            /** true iff the type represented by _c *this is the same as the type
             *  represented by @tparam T
             *
             *  Warning: comparing typeinfo address can give false negatives.
             *           suspect this is caused by problems coalescing linker symbols
             *           in the clang toolchain.
             **/
            template<typename T>
            [[deprecated]]
            bool is_native() const {
                if (this->native_typeinfo()) {
                    /* reminder: typeid(T).name() is 'interesting' but not intended
                     *           to be human-readable.  It's not how compiler labels
                     *           a type for a human reader
                     */
                    return ((this->native_typeinfo() == &typeid(T))
                            || (this->native_typeinfo()->hash_code() == typeid(T).hash_code())
                            || (this->native_typeinfo()->name() == typeid(T).name()));
                } else {
                    /** if this type was established via Reflect::require<T1>(),
                     *  then .canonical_name is computed by type_name<T>()
                     *
                     *  (see demangle.hh in xo-refcnt,  which post-processes __PRETTY_FUNCTION__
                     *   or __FUNCSIG__)
                     *
                     *  To manually construct an equivalent type,
                     *  it's necessary to:
                     *  1. construct a unique and unambiguous canonical name for the type
                     *  2. be aware that type will only be recognized as equivalent to
                     *     a natively-reflected type if canonical name matches exactly.
                     **/

                    /** FOR NOW: give up. **/
                    throw std::runtime_error("TypeDescrBase::is_native: not implemented for manually-constructed TypeDescr objects.  Prefer is_native2()");
                }
            } /*is_native*/

            /** safe downcast -- like dynamic_cast<>,  but does not require a source type.
             *
             *  TODO: need variation on this to correctly-handle function types,
             *        since for exampple cast from void* -> void (*)() is not allowed
             *
             *  WARNING: relies on deprecated is_native<T>().  Application code should prefer any of:
             *  1. recover_native2(src_td, src_address)
             *  2. Reflect::recover_native<T>(src_td, src_address)
             *  3. TaggedPtr(src_td,src_address).recover_native<T>()
             *  instead of src_td->recover_native<T>()
             *
             *  (note: awkwardness here is that we don't have access to {Reflect.hpp, TaggedPtr.hpp}
             *   from this .hpp file,  since TypeDescr.hpp is included by those headers)
             **/
            template<typename T>
            [[deprecated]]
            T * recover_native(void * address) const {
                if (this->is_native<T>()) {
                    return reinterpret_cast<T *>(address);
                } else {
                    return nullptr;
                }
            } /*recover_native*/

            /** safe downcast -- like dynamic_cast<>,  but does not require a source type.
             *
             *  Application code should prefer TaggedPtr::recover_native<T>()
             *
             *  TODO: need variation on this to correctly-handle function types,
             *        since for exampple cast from void* -> void (*)() is not allowed
             **/
            template<typename T>
            T * recover_native2(TypeDescr address_td, void * address) const {
                if (this == address_td) {
                    return reinterpret_cast<T *>(address);
                } else {
                    return nullptr;
                }
            } /*recover_native2*/

            /** @brief what kind of number this type is, if any.
             *  With size(), this gives the width-named predicates below.
             *  See NumericKind.hpp
             **/
            NumericKind numeric_kind() const { return invoker_->numeric_kind(); }

            /* These ask kind-and-width rather than type identity, and there
             * is a subtle point we need to be careful of:
             * 1. in c++, 'long' and 'long long' are required to be
             *    distinct types.  The two types can have the same size however!
             * 2. Reflect lookup is based on type _identity_,
             *    so Reflect::reflect<long>() != Reflect::reflect<long long>()
             *    is guaranteed.
             * 3. In XO we really want explicit widths.
             *    i.e. we want say 'i64', 'u32' etc.
             * 4. Unfortunately this is ambiguous as far as
             *    C++ type identity is concerned.  std::int64_t could be
             *    'long' or 'long long', but not both.
             * 5. So ask the representation directly: NumericKind for the
             *    kind, size() for the width.  Both spellings of a 64-bit
             *    signed integer then answer is_i64() on every host, where
             *    is_native<std::int64_t>() answered for only the one the
             *    host happened to name (.xo-backlog/xo-reflect/issues/10)
             */
            bool is_i32() const {
                return ((this->numeric_kind() == NumericKind::nk_signed_integer)
                        && (this->size() == 4));
            }
            bool is_i64() const {
                return ((this->numeric_kind() == NumericKind::nk_signed_integer)
                        && (this->size() == 8));
            }
            bool is_i128() const {
                return ((this->numeric_kind() == NumericKind::nk_signed_integer)
                        && (this->size() == 16));
            }
            /** true iff an 8-byte floating-point type.
             *
             *  Deliberately symmetric with is_i64(): the question is the
             *  representation, not which type 'double' names.  On a target
             *  where long double is binary64 (arm64 darwin) this answers
             *  true for long double too, and false on one where it is wider
             *  (RC, 2026-12-20)
             **/
            bool is_f64() const {
                return ((this->numeric_kind() == NumericKind::nk_floating_point)
                        && (this->size() == 8));
            }

            bool is_pointer() const { return this->tdextra_->is_pointer(); }
            bool is_vector() const { return this->tdextra_->is_vector(); }
            bool is_struct() const { return this->tdextra_->is_struct(); }
            bool is_function() const { return this->tdextra_->is_function(); }
            /** true iff a map: see map_info() **/
            bool is_map() const { return this->tdextra_->is_map(); }
            /** true iff a reflected enum: see EnumReflector, enum_info() **/
            bool is_enum() const { return this->tdextra_->is_enum(); }
            /** true iff a std::atomic<T>: see std_atomic_info() **/
            bool is_std_atomic() const { return this->tdextra_->is_std_atomic(); }
            /** true iff a transparent wrapper: see wrapper_info() **/
            bool is_wrapper() const { return this->tdextra_->is_wrapper(); }
            /** true iff a lockable: see lockable_info() **/
            bool is_lockable() const { return this->tdextra_->is_lockable(); }

            /* given a T-instance object,  return tagged pointer with T replaced
             * by the most-derived-subtype of T to which *object belongs.
             * This works only for descendants of reflect::SelfTagging
             */
            TaggedPtr most_derived_self_tp(void * object) const;

            /* if generalized vector (std::vector<T>, std::array<T,N>, ..):
             *   .n_child() reports #of elements
             * if struct/class:
             *   .n_child() reports #of instance variables (that have been reflected)
             */
            uint32_t n_child(void * object) const { return this->tdextra_->n_child(object); }
            /** number of children,  if that number is fixed at compile time.  otherwise 0
             **/
            uint32_t n_child_fixed() const { return this->tdextra_->n_child_fixed(); }
            /** TypeDescr for i'th child,  using only information available at compile time.
             *  e.g. for vectors/pointers, always returns ElementType.
             **/
            TypeDescr fixed_child_td(uint32_t i) const { return this->tdextra_->fixed_child_td(i); }
            /** TaggedPtr to child @p i.
             *  Will report most-derived-type for type tag,
             *  so may refer to a proper subtype (e.g. derived class) of the type
             *  reported by @c fixed_child_td(i)
             **/
            TaggedPtr child_tp(uint32_t i, void * object) const;

            /* require:
             * - .is_struct() = true
             * - i in [0 .. .n_child() - 1]
             */
            std::string const & struct_member_name(uint32_t i) const {
                return this->tdextra_->struct_member_name(i);
            }

            /* fetch runtime description for i'th reflected instance variable.
             *
             * require:
             * - .is_struct() = true
             * - i in [0 .. .n_child() - 1]
             */
            StructMember const & struct_member(uint32_t i) const {
                StructMember const * sm = this->tdextra_->struct_member(i);

                assert(sm);
                return *sm;
            } /*struct_member*/

            /** how lifetime of an instance of this type
             *  relates to lifetime of its children.
             **/
            Ownership child_edge_ownership() const { return this->tdextra_->child_edge_ownership(); }

            /** number of parent types declared (StructReflector::adopt_parent) **/
            uint32_t n_parent() const { return this->tdextra_->n_parent(); }
            /** parent type @p i.  require: i < n_parent() **/
            TypeDescr parent_td(uint32_t i) const { return this->tdextra_->parent_td(i); }
            /** true iff this type is @p base, or derives from it through
             *  declared parents (transitively).  A base not declared with
             *  adopt_parent is not seen
             **/
            bool is_derived_from(TypeDescr base) const;

            /** number of distinct lockables guarding this struct's members **/
            uint32_t n_guard() const { return this->tdextra_->n_guard(); }
            /** lockable @p g of the struct at @p object.  require: g < n_guard() **/
            TaggedPtr guard_tp(uint32_t g, void * object) const;

            /** nullptr for non-function types **/
            const FunctionTdxInfo * fn_info() const { return this->tdextra_->fn_info(); }
            /** enumerators of a reflected enum; nullptr otherwise **/
            const EnumTdx * enum_info() const { return this->tdextra_->enum_info(); }
            /** load and value type of a std::atomic<T>; nullptr otherwise **/
            const StdAtomicTdx * std_atomic_info() const { return this->tdextra_->std_atomic_info(); }
            /** the wrapped member of a transparent wrapper; nullptr otherwise **/
            const WrapperTdx * wrapper_info() const { return this->tdextra_->wrapper_info(); }
            /** reader lock operations of a lockable; nullptr otherwise **/
            const LockableTdx * lockable_info() const { return this->tdextra_->lockable_info(); }
            /** key/value types and entries of a map; nullptr otherwise **/
            const MapTdx * map_info() const { return this->tdextra_->map_info(); }
            uint32_t n_fn_arg() const { return this->tdextra_->n_fn_arg(); }

            /* require:
             * - .is_function() = true
             */
            TypeDescr fn_retval() const { return this->tdextra_->fn_retval(); }
            TypeDescr fn_arg(uint32_t i) const { return this->tdextra_->fn_arg(i); }
            bool fn_is_noexcept() const { return this->tdextra_->fn_is_noexcept(); }
            /** function pointer or std::function **/
            FunctionRepr fn_repr() const { return this->tdextra_->fn_repr(); }
            /** true iff the function at @p object is set: a non-null
             *  function pointer, a non-empty std::function
             **/
            bool fn_is_set(void * object) const { return this->tdextra_->fn_is_set(object); }
            /** which kind of pointer-like type (mt_pointer): raw, smart, reference **/
            PointerRepr pointer_repr() const { return this->tdextra_->pointer_repr(); }

            /** structured pretty-printing: render this type description into
             *  @p sink as  <TypeDescr :id .. :canonical_name .. ..>
             *
             *  See TypeDescr_pp.hpp for the Prettifier<> hookup, and
             *  TypeDescr_ppdetail.hpp for the legacy xo-indentlog equivalent.
             **/
            void pretty(xo::pp::PpSink & sink) const;

            std::string display_string() const;

            /* mark this TypeDescr complete;
             * returns the value of .complete_flag from _before_
             * this call
             */
            bool mark_complete();

            /* call this once to attach extended type information to a type-description
             * (e.g. description of struct members for a record type)
             */
            void assign_tdextra(detail::Invoker * invoker,
                                std::unique_ptr<TypeDescrExtra> tdx) {
                this->complete_flag_ = true;
                this->invoker_ = invoker;
                this->tdextra_ = std::move(tdx);
            }

            // ----- actions -----

        private:
            TypeDescrBase(TypeId id,
                          const std::type_info * tinfo,
                          const std::string & canonical_name,
                          std::unique_ptr<TypeDescrExtra> tdextra,
                          detail::Invoker * invoker);

            void assign_native_tinfo(const std::type_info * tinfo) {
                assert(!native_typeinfo_);
                native_typeinfo_ = tinfo;
            }

        private:
            /* invariant:
             * - for all TypeDescrImpl instances x:
             *   - s_type_table_v[x->id()] = x
             *   - s_native_type_table_map[TypeInfoRef(x->typeinfo())] = x
             */

            /** vector of all TypeDescr instances, indexed by TypeId.  singleton. **/
            static std::vector<std::unique_ptr<TypeDescrBase>> s_type_table_v;

            /** hashmap of all TypeDescr instances,
             *  indexed by canonical_name.
             *
             *  For manually-constructed TypeDescr instances
             *  (see xo-expression for use-case) we require:
             *
             *  - TypeDescr::canonical_name uniquely identifies type
             *  - to interact with an actually-equivalent type T
             *    constructed by c++ compiler,  we need
             *    to use the same canonical name that the compiler uses.
             *
             *    See type xo::reflect::type_name<>() [in demangle.hpp under xo-refcnt]
             *    for implementation
             **/
            static std::unordered_map<std::string, TypeDescrBase*> s_canonical_type_table_map;

            /** hashmap of all native TypeDescr instances,
             *  indexed by typeinfo. singleton.
             **/
            static std::unordered_map<TypeInfoRef, TypeDescrBase *> s_native_type_table_map;

            /** hashmap of (presumed) duplicate TypeInfoRef values.
             *  This happens with clang sometimes when the same type is referenced
             *  from multiple modules (i.e. shared libs).
             **/
            static std::unordered_map<TypeInfoRef, TypeDescrBase *> s_coalesced_type_table_map;

            /** map from a vector of TypeDescr objects:
             *    [Retval, Arg1, ...Argn]
             *  to TypeDescr for function type
             *    Retval(*)(Arg1..Argn)
             *
             *  Use these to unique-ify function types across:
             *  - types sourced natively from c++ compiler
             *  - types manually constructed (e.g. see Lambda.cpp in xo-expression)
             **/
            static std::unordered_map<FunctionTdxInfo, TypeDescrBase *> s_function_type_map;

        private:
            /** unique id# for this type **/
            TypeId id_;

            /** typeinfo for type T,  if available.  nullptr otherwise.
             *
             *  1. Always available for type-descriptions constructed via Reflect::require<T>.
             *  2. Always missing for manually-constructed TypeDescr instances, for example
             *     see Lambda.cpp in xo-expression.
             **/
            std::type_info const * native_typeinfo_ = nullptr;

            /** canonical name for this type (see demangle.hpp for type_name<T>())
             * e.g.
             *   xo::option::Px2
             *
             * NOTE: if we only had to deal with types created via Reflect::reflect<T>(),
             *       then canonical_name could be string_view.  For manually-constructed
             *       types,  there is no compiler-generated C-string constant to reference,
             *       so need to use std::string here
             **/
            std::string canonical_name_;

            /** .canonical_name for display, without excess detail:
             *  - no namespace qualifiers, template arguments' included
             *    ({anonymous}:: too);
             *  - xo::ref::intrusive_ptr<T> as rp<T>, as xo code writes it;
             *  - no standard-library default template arguments
             *    (allocator, char_traits, default_delete, hash, equal_to, less);
             *  - basic_string<char> as string;
             *  - no space before '>', '*' or '&' -- the same whichever compiler
             *    spelled .canonical_name ("Foo *" under clang, "Foo*" under gcc).
             *  e.g.
             *    xo::option::Px2                                   -> Px2
             *    xo::ref::intrusive_ptr<xo::web::DynamicEndpoint>  -> rp<DynamicEndpoint>
             *  Not unique: a::Foo and b::Foo share one
             **/
            std::string short_name_;

            /** set to true once final value for .tdextra is established
             * intially all TypeDescr objects will use AtomicTdx for .tdextra
             * Reflect::require() upgrades .tdextra for particular types.
             * When that procedure makes a decision for a type T,
             * .complete_flag will be set to true for the corresponding TypeDescrBase instance
             **/
            bool complete_flag_ = false;

            /** capture basic instance-management operations for this type.
             *  Given an instance T x:
             *  - invoker_->dtor(&x) invokes T::~T()
             **/
            detail::Invoker * invoker_;

            /** additional type information that either:
             * (a) isn't universal across all types,
             *     e.g. dereferencing instance of a pointer type
             * (b) can't be captured with template-fu,
             *     e.g. struct member names
             *
             * generally .tdextra will be populated some time after TypeDescrBase's ctor exits.
             * This is necessary because of (b) above,  also because of possibility of recursive
             * types.
             **/
            std::unique_ptr<TypeDescrExtra> tdextra_;
        }; /*TypeDescrBase*/
    } /*reflect*/
} /*xo*/

namespace xo::pp {
    template <>
    struct Prettifier<xo::reflect::TypeId> {
        static void print(PpSink & sink, const xo::reflect::TypeId & x) {
            sink.pp(x.id());
        }
    };

    template <>
    struct Prettifier<xo::reflect::TypeDescrBase> {
        static void print(PpSink & sink, const xo::reflect::TypeDescrBase & td) {
            td.pretty(sink);
        }
    };

    /** TypeDescr is a pointer (const TypeDescrBase *).
     *
     *  A null descriptor renders as "<nullptr>".
     **/
    template <>
    struct Prettifier<xo::reflect::TypeDescr> {
        static void print(PpSink & sink, xo::reflect::TypeDescr td) {
            if (td)
                td->pretty(sink);
            else
                sink.put("<nullptr>");
        }
    };

}

namespace xo::reflect {
    /* tag to drive overload resolution */
    struct reflected_types_printer {};
}

namespace xo::pp {
    template<>
    struct Prettifier<xo::reflect::reflected_types_printer> {
        static void print(PpSink & sink, const xo::reflect::reflected_types_printer &) {
            using xo::reflect::TypeDescrBase;

            TypeDescrBase::print_reflected_types(sink);
        }
    };
}

namespace xo::reflect {
    class TypeDescrTable {
    public:
        static TypeDescrTable * instance() { return &s_instance; }

    private:
        /** initialize with builtin atomic types:
         *    float, double, char, short, int, long, bool
         **/
        TypeDescrTable();

    private:
        static TypeDescrTable s_instance;
    };
} /*namespace xo::reflect*/

/* NB: printing hookups live in separate headers, so TypeDescr.hpp itself
 * carries no pretty-printing vocabulary:
 *   TypeDescr_pp.hpp        ppsink Prettifier<>       (the native one)
 *   TypeDescr_ppdetail.hpp  legacy xo-indentlog ppdetail<>  (transitional)
 */

namespace std {
    /** @brief overload for hashing xo::reflect::FunctionTdxInfo objects
     **/
    template <>
    struct hash<xo::reflect::FunctionTdxInfo> {
        inline size_t operator()(const xo::reflect::FunctionTdxInfo & x) const noexcept {
            /* we can hash on addresses,  since TypeDescr objects are immutable */
            std::size_t h = hash<xo::reflect::TypeDescr>{}(x.retval_td_);

            for (std::size_t i = 0, n = x.arg_td_v_.size(); i < n; ++i) {
                h = (h << 1) ^ hash<xo::reflect::TypeDescr>{}(x.arg_td_v_[i]);
            }

            h = (h << 1) ^ (x.is_noexcept_ ? 1 : 0);
            h = (h << 1) ^ static_cast<std::size_t>(x.repr_);

            return h;
        }
    };
}

/* end TypeDescr.hpp */
