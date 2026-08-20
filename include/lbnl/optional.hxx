// optional.hxx
#pragma once
#include <compare>
#include <optional>
#include <variant>
#include <type_traits>
#include <utility>
#include <functional>

namespace lbnl
{

    // Detect std::optional<T>
    template<typename T>
    struct is_std_optional : std::false_type
    {};
    template<typename T>
    struct is_std_optional<std::optional<T>> : std::true_type
    {};

    // Primary template; specialization appears later
    template<typename T>
    struct is_optional_ext;

    // Forward-declare the class so we can mention it in helper decls
    template<typename U>
    class OptionalExt;

    // ---- declare helpers (no bodies!) so and_then can call them
    namespace detail
    {
        template<class R>
        constexpr auto to_ext_empty();

        template<class R>
        constexpr auto to_ext_from(R && r);

        //! A type the monadic operations accept as "an optional": the C++23-shaped
        //! forms require the callable to return one of these.
        template<typename Candidate>
        concept optional_like =
          is_std_optional<Candidate>::value || is_optional_ext<Candidate>::value;
    }   // namespace detail

    // ---------------- OptionalExt ----------------
    template<typename T>
    class OptionalExt
    {
    public:
        using value_type = T;

        explicit constexpr OptionalExt(std::optional<T> opt) : m_opt(std::move(opt))
        {}

        //! Check if the optional contains a value
        [[nodiscard]] constexpr bool has_value() const noexcept
        {
            return m_opt.has_value();
        }

        //! Explicit bool conversion operator
        [[nodiscard]] constexpr explicit operator bool() const noexcept
        {
            return has_value();
        }

        //! Access the contained value (undefined behavior if empty)
        [[nodiscard]] constexpr const T & operator*() const noexcept
        {
            return *m_opt;
        }

        //! Access the contained value (undefined behavior if empty)
        [[nodiscard]] constexpr T & operator*() noexcept
        {
            return *m_opt;
        }

        //! Access member of the contained value (undefined behavior if empty)
        [[nodiscard]] constexpr const T * operator->() const noexcept
        {
            return m_opt.operator->();
        }

        //! Access member of the contained value (undefined behavior if empty)
        [[nodiscard]] constexpr T * operator->() noexcept
        {
            return m_opt.operator->();
        }

        //! Chains an operation on success. Matches C++23 std::optional::and_then:
        //! the function must return std::optional (or OptionalExt).
        template<typename Func>
            requires detail::optional_like<std::remove_cvref_t<std::invoke_result_t<Func, const T &>>>
        constexpr auto and_then(Func && func) const &
        {
            using RR = std::remove_cvref_t<std::invoke_result_t<Func, const T &>>;
            if(!m_opt)
            {
                return detail::to_ext_empty<RR>();
            }
            return detail::to_ext_from(std::invoke(std::forward<Func>(func), *m_opt));
        }

        //! Rvalue overload: moves the contained value into the function
        //! (matches C++23 semantics).
        template<typename Func>
            requires detail::optional_like<std::remove_cvref_t<std::invoke_result_t<Func, T &&>>>
        constexpr auto and_then(Func && func) &&
        {
            using RR = std::remove_cvref_t<std::invoke_result_t<Func, T &&>>;
            if(!m_opt)
            {
                return detail::to_ext_empty<RR>();
            }
            return detail::to_ext_from(std::invoke(std::forward<Func>(func), std::move(*m_opt)));
        }

        //! DEPRECATED shape: C++23 std::optional::and_then rejects void-returning
        //! functions, so this call site will not survive the C++23 cutover.
        template<typename Func>
            requires std::is_void_v<std::invoke_result_t<Func, const T &>>
        [[deprecated("void-returning and_then has no C++23 equivalent; use an if statement instead")]]
        constexpr auto and_then(Func && func) const &
        {
            if(!m_opt)
            {
                return OptionalExt<std::monostate>(std::nullopt);
            }
            std::invoke(std::forward<Func>(func), *m_opt);
            return OptionalExt<std::monostate>(std::monostate{});
        }

        //! DEPRECATED shape: C++23 std::optional::and_then requires an
        //! optional-returning function; plain-value transforms belong to transform().
        template<typename Func>
            requires(!std::is_void_v<std::invoke_result_t<Func, const T &>>
                     && !detail::optional_like<std::remove_cvref_t<std::invoke_result_t<Func, const T &>>>)
        [[deprecated("and_then with a plain-value function is not C++23; use transform() instead")]]
        constexpr auto and_then(Func && func) const &
        {
            return transform(std::forward<Func>(func));
        }

        //! Fallback when empty. Matches C++23 std::optional::or_else: the function
        //! must return std::optional<T> (or OptionalExt<T>).
        template<typename Func>
            requires detail::optional_like<std::remove_cvref_t<std::invoke_result_t<Func>>>
        constexpr auto or_else(Func && func) const &
        {
            if(m_opt)
            {
                return *this;
            }
            return detail::to_ext_from(std::invoke(std::forward<Func>(func)));
        }

        //! Rvalue overload: moves the value through on success
        //! (matches C++23 semantics).
        template<typename Func>
            requires detail::optional_like<std::remove_cvref_t<std::invoke_result_t<Func>>>
        constexpr auto or_else(Func && func) &&
        {
            if(m_opt)
            {
                return std::move(*this);
            }
            return detail::to_ext_from(std::invoke(std::forward<Func>(func)));
        }

        //! DEPRECATED shape: C++23 std::optional::or_else requires an
        //! optional-returning function; a plain fallback value belongs to value_or().
        template<typename Func>
            requires(!std::is_void_v<std::invoke_result_t<Func>>
                     && !detail::optional_like<std::remove_cvref_t<std::invoke_result_t<Func>>>)
        [[deprecated("or_else with a plain-value function is not C++23; use value_or() instead")]]
        constexpr auto or_else(Func && func) const &
        {
            if(m_opt)
            {
                return *this;
            }
            return OptionalExt<T>(std::invoke(std::forward<Func>(func)));
        }

        //! DEPRECATED shape: C++23 std::optional::or_else rejects void-returning
        //! functions, so this call site will not survive the C++23 cutover.
        template<typename Func>
            requires std::is_void_v<std::invoke_result_t<Func>>
        [[deprecated("void-returning or_else has no C++23 equivalent; use an if statement instead")]]
        constexpr auto or_else(Func && func) const &
        {
            if(!m_opt)
            {
                std::invoke(std::forward<Func>(func));
            }
            return OptionalExt<std::monostate>(std::monostate{});
        }

        //! Returns the contained value if present, or a fallback value otherwise.
        template<typename U>
        [[nodiscard]] constexpr T value_or(U && fallback) const &
        {
            return m_opt.value_or(std::forward<U>(fallback));
        }

        //! Rvalue overload: moves the contained value out (matches C++23 semantics).
        template<typename U>
        [[nodiscard]] constexpr T value_or(U && fallback) &&
        {
            return std::move(m_opt).value_or(std::forward<U>(fallback));
        }

        //! Transforms the contained value. Matches C++23 std::optional::transform:
        //! the function returns a plain value.
        template<typename Func>
        constexpr auto transform(Func && func) const &
        {
            using U = std::invoke_result_t<Func, const T &>;
            if(m_opt)
            {
                return OptionalExt<U>(std::invoke(std::forward<Func>(func), *m_opt));
            }
            else
            {
                return OptionalExt<U>(std::nullopt);
            }
        }

        //! Rvalue overload: moves the contained value into the function
        //! (matches C++23 semantics).
        template<typename Func>
        constexpr auto transform(Func && func) &&
        {
            using U = std::remove_cvref_t<std::invoke_result_t<Func, T &&>>;
            if(m_opt)
            {
                return OptionalExt<U>(std::invoke(std::forward<Func>(func), std::move(*m_opt)));
            }
            else
            {
                return OptionalExt<U>(std::nullopt);
            }
        }

        //! Access the underlying std::optional<T>
        [[nodiscard]] constexpr const std::optional<T> & raw() const noexcept
        {
            return m_opt;
        }

        //
        // Comparisons, mirroring std::optional. Hidden friends found by ADL.
        // C++20 synthesizes operator!=, the reversed forms (nullopt == opt,
        // value == opt), and the relational operators (<, <=, >, >=) from these.
        // An empty optional compares less than any engaged one.
        //
        [[nodiscard]] friend constexpr bool operator==(const OptionalExt & lhs, const OptionalExt & rhs)
            requires std::equality_comparable<T>
        {
            if(lhs.has_value() != rhs.has_value())
            {
                return false;
            }
            return !lhs.has_value() || (*lhs == *rhs);
        }

        [[nodiscard]] friend constexpr bool operator==(const OptionalExt & lhs, std::nullopt_t) noexcept
        {
            return !lhs.has_value();
        }

        [[nodiscard]] friend constexpr bool operator==(const OptionalExt & lhs, const T & val)
            requires std::equality_comparable<T>
        {
            return lhs.has_value() && (*lhs == val);
        }

        [[nodiscard]] friend constexpr auto operator<=>(const OptionalExt & lhs, const OptionalExt & rhs)
            requires std::three_way_comparable<T>
        {
            if(lhs.has_value() && rhs.has_value())
            {
                return *lhs <=> *rhs;
            }
            return static_cast<std::compare_three_way_result_t<T>>(lhs.has_value() <=> rhs.has_value());
        }

        [[nodiscard]] friend constexpr std::strong_ordering operator<=>(const OptionalExt & lhs,
                                                                        std::nullopt_t) noexcept
        {
            return lhs.has_value() <=> false;
        }

        [[nodiscard]] friend constexpr auto operator<=>(const OptionalExt & lhs, const T & val)
            requires std::three_way_comparable<T>
        {
            if(lhs.has_value())
            {
                return *lhs <=> val;
            }
            return static_cast<std::compare_three_way_result_t<T>>(std::strong_ordering::less);
        }

    private:
        std::optional<T> m_opt;
    };

    // Trait to detect lbnl::OptionalExt<T>
    template<typename T>
    struct is_optional_ext : std::false_type
    {};
    template<typename T>
    struct is_optional_ext<lbnl::OptionalExt<T>> : std::true_type
    {};

    // ---- define helpers *after* class & specialization
    namespace detail
    {

        template<class R>
        constexpr auto to_ext_empty()
        {
            using RR = std::remove_cvref_t<R>;
            if constexpr(std::is_void_v<RR>)
            {
                return OptionalExt<std::monostate>(std::nullopt);
            }
            else if constexpr(is_std_optional<RR>::value)
            {
                using U = typename RR::value_type;
                return OptionalExt<U>(std::nullopt);
            }
            else if constexpr(is_optional_ext<RR>::value)
            {
                using U = typename RR::value_type;
                return OptionalExt<U>(std::nullopt);
            }
            else
            {
                using U = RR;
                return OptionalExt<U>(std::nullopt);
            }
        }

        template<class R>
        constexpr auto to_ext_from(R && r)
        {
            using RR = std::remove_cvref_t<R>;
            if constexpr(is_std_optional<RR>::value)
            {
                using U = typename RR::value_type;
                return OptionalExt<U>(std::forward<R>(r));
            }
            else if constexpr(is_optional_ext<RR>::value)
            {
                return std::forward<R>(r);   // already OptionalExt<U>
            }
            else
            {
                using U = RR;
                return OptionalExt<U>(std::forward<R>(r));
            }
        }

    }   // namespace detail

    // Adapter: lift a std::optional<T> into the monadic OptionalExt<T>.
    template<typename T>
    [[nodiscard]] constexpr auto extend(const std::optional<T> & opt)
    {
        return OptionalExt<T>(opt);
    }

    // Rvalue overload: a temporary optional (e.g. a function result) moves into the
    // wrapper instead of being copied.
    template<typename T>
    [[nodiscard]] constexpr auto extend(std::optional<T> && opt)
    {
        return OptionalExt<T>(std::move(opt));
    }

    // Variant helper
    template<typename T, typename Variant>
    constexpr bool is_in_variant_v = false;

    template<typename T, typename... Ts>
    constexpr bool is_in_variant_v<T, std::variant<Ts...>> = (std::is_same_v<T, Ts> || ...);

    template<typename T, typename Variant>
    [[nodiscard]] constexpr std::enable_if_t<is_in_variant_v<T, Variant>, std::optional<T>>
      get_if_opt(const Variant & variant)
    {
        if(const auto * ptr = std::get_if<T>(&variant))
            return *ptr;
        return std::nullopt;
    }

}   // namespace lbnl
