// cpp
#pragma once

#include <variant>
#include <type_traits>
#include <functional>
#include <utility>

namespace lbnl
{

    //
    // Unexpected<E>: wrapper to disambiguate error values from success values
    // Similar to C++23's std::unexpected
    //
    template<typename E>
    struct Unexpected
    {
        E error;

        constexpr explicit Unexpected(E e) : error(std::move(e))
        {}
    };

    // Deduction guide for Unexpected
    template<typename E>
    Unexpected(E) -> Unexpected<E>;

    // Forward declaration
    template<typename T, typename E>
    class ExpectedExt;

    //
    // Trait to detect if something is an ExpectedExt
    //
    template<typename T>
    struct is_expected_ext : std::false_type
    {};

    template<typename T, typename E>
    struct is_expected_ext<ExpectedExt<T, E>> : std::true_type
    {};

    //
    // ExpectedExt<T, E>: like std::expected<T, E> in C++23
    //
    template<typename T, typename E>
    class ExpectedExt
    {
    public:
        using value_type = T;
        using error_type = E;

        // defaulted special members
        constexpr ExpectedExt() = delete;
        constexpr ExpectedExt(const ExpectedExt &) = default;
        constexpr ExpectedExt(ExpectedExt &&) = default;
        constexpr ExpectedExt & operator=(const ExpectedExt &) = default;
        constexpr ExpectedExt & operator=(ExpectedExt &&) = default;
        ~ExpectedExt() = default;

        // Construct from value (implicit)
        constexpr ExpectedExt(T val) : m_data(ValueBox{std::move(val)})
        {}

        // Construct from Unexpected wrapper (implicit) - disambiguates errors
        constexpr ExpectedExt(Unexpected<E> err) : m_data(ErrorBox{std::move(err.error)})
        {}

        [[nodiscard]] constexpr bool has_value() const noexcept
        {
            return std::holds_alternative<ValueBox>(m_data);
        }

        [[nodiscard]] constexpr explicit operator bool() const noexcept
        {
            return has_value();
        }

        [[nodiscard]] constexpr const T & value() const
        {
            return std::get<ValueBox>(m_data).data;
        }

        [[nodiscard]] constexpr T & value()
        {
            return std::get<ValueBox>(m_data).data;
        }

        //! Member access on the contained value, matching std::expected.
        [[nodiscard]] constexpr const T * operator->() const
        {
            return &value();
        }

        [[nodiscard]] constexpr T * operator->()
        {
            return &value();
        }

        //! Dereference to the contained value, matching std::expected.
        [[nodiscard]] constexpr const T & operator*() const
        {
            return value();
        }

        [[nodiscard]] constexpr T & operator*()
        {
            return value();
        }

        [[nodiscard]] constexpr const E & error() const
        {
            return std::get<ErrorBox>(m_data).data;
        }

        [[nodiscard]] constexpr E & error()
        {
            return std::get<ErrorBox>(m_data).data;
        }

        //! Returns the contained value or the provided alternative
        template<typename U>
        [[nodiscard]] constexpr T value_or(U && alt) const &
        {
            return has_value() ? value() : static_cast<T>(std::forward<U>(alt));
        }

        //! Rvalue overload: moves the contained value out (matches C++23 semantics).
        template<typename U>
        [[nodiscard]] constexpr T value_or(U && alt) &&
        {
            return has_value() ? std::move(value()) : static_cast<T>(std::forward<U>(alt));
        }

        //! Chains an operation on success. The function must return ExpectedExt<U, E>.
        //! For plain-value transforms, use transform() instead (matches C++23 semantics).
        template<typename Func>
        [[nodiscard]] constexpr auto and_then(Func && func) const &
        {
            using Raw = std::invoke_result_t<Func, const T &>;
            static_assert(is_expected_ext<Raw>::value,
                          "and_then requires a function returning ExpectedExt; "
                          "use transform() for plain values");

            using U = typename Raw::value_type;
            using Ret = ExpectedExt<U, E>;
            if(!has_value())
            {
                return Ret(Unexpected<E>(error()));
            }
            return std::invoke(std::forward<Func>(func), value());
        }

        //! Rvalue overload: moves the contained value into the function, so chaining
        //! on a temporary never copies a heavy payload (matches C++23 semantics).
        template<typename Func>
        [[nodiscard]] constexpr auto and_then(Func && func) &&
        {
            using Raw = std::remove_cvref_t<std::invoke_result_t<Func, T &&>>;
            static_assert(is_expected_ext<Raw>::value,
                          "and_then requires a function returning ExpectedExt; "
                          "use transform() for plain values");

            using U = typename Raw::value_type;
            using Ret = ExpectedExt<U, E>;
            if(!has_value())
            {
                return Ret(Unexpected<E>(std::move(error())));
            }
            return std::invoke(std::forward<Func>(func), std::move(value()));
        }

        //! Fallback handler if there's an error
        template<typename Func>
        [[nodiscard]] constexpr auto or_else(Func && func) const &
        {
            if(has_value())
            {
                return *this;
            }
            else
            {
                return std::invoke(std::forward<Func>(func), error());
            }
        }

        //! Rvalue overload: moves the value through on success and moves the error
        //! into the fallback (matches C++23 semantics).
        template<typename Func>
        [[nodiscard]] constexpr auto or_else(Func && func) &&
        {
            if(has_value())
            {
                return std::move(*this);
            }
            else
            {
                return std::invoke(std::forward<Func>(func), std::move(error()));
            }
        }

        //! Transforms the success value. The function returns a plain value (not ExpectedExt).
        //! Matches C++23 std::expected::transform.
        template<typename Func>
        [[nodiscard]] constexpr auto transform(Func && func) const &
        {
            using U = std::remove_cvref_t<std::invoke_result_t<Func, const T &>>;

            if(has_value())
            {
                return ExpectedExt<U, E>(std::invoke(std::forward<Func>(func), value()));
            }
            else
            {
                return ExpectedExt<U, E>(Unexpected<E>(error()));
            }
        }

        //! Rvalue overload: moves the contained value into the function
        //! (matches C++23 semantics).
        template<typename Func>
        [[nodiscard]] constexpr auto transform(Func && func) &&
        {
            using U = std::remove_cvref_t<std::invoke_result_t<Func, T &&>>;

            if(has_value())
            {
                return ExpectedExt<U, E>(std::invoke(std::forward<Func>(func), std::move(value())));
            }
            else
            {
                return ExpectedExt<U, E>(Unexpected<E>(std::move(error())));
            }
        }

        //! Transforms the error value. Matches C++23 std::expected::transform_error.
        template<typename Func>
        [[nodiscard]] constexpr auto transform_error(Func && func) const &
        {
            using E2 = std::remove_cvref_t<std::invoke_result_t<Func, const E &>>;

            if(has_value())
            {
                return ExpectedExt<T, E2>(value());
            }
            else
            {
                return ExpectedExt<T, E2>(Unexpected<E2>(std::invoke(std::forward<Func>(func), error())));
            }
        }

        //! Rvalue overload: moves the value through and moves the error into the
        //! function (matches C++23 semantics).
        template<typename Func>
        [[nodiscard]] constexpr auto transform_error(Func && func) &&
        {
            using E2 = std::remove_cvref_t<std::invoke_result_t<Func, E &&>>;

            if(has_value())
            {
                return ExpectedExt<T, E2>(std::move(value()));
            }
            else
            {
                return ExpectedExt<T, E2>(
                  Unexpected<E2>(std::invoke(std::forward<Func>(func), std::move(error()))));
            }
        }

        //
        // Equality, mirroring std::expected. Defined as hidden friends so they are
        // found by ADL only for ExpectedExt arguments. C++20 synthesizes operator!=
        // and the reversed forms (value == expected, Unexpected == expected) from
        // these. std::expected intentionally has NO ordering operators (an
        // value-or-error has no natural order), so none are provided here.
        //
        [[nodiscard]] friend constexpr bool operator==(const ExpectedExt & lhs, const ExpectedExt & rhs)
        {
            if(lhs.has_value() != rhs.has_value())
            {
                return false;
            }
            return lhs.has_value() ? (lhs.value() == rhs.value()) : (lhs.error() == rhs.error());
        }

        [[nodiscard]] friend constexpr bool operator==(const ExpectedExt & lhs, const T & val)
        {
            return lhs.has_value() && lhs.value() == val;
        }

        [[nodiscard]] friend constexpr bool operator==(const ExpectedExt & lhs, const Unexpected<E> & unex)
        {
            return !lhs.has_value() && lhs.error() == unex.error;
        }

    private:
        struct ValueBox
        {
            T data;
        };
        struct ErrorBox
        {
            E data;
        };
        std::variant<ValueBox, ErrorBox> m_data;
    };

    //
    // Convenience constructors
    //
    template<typename T, typename E>
    [[nodiscard]] constexpr ExpectedExt<T, E> make_expected(T value)
    {
        return ExpectedExt<T, E>(std::move(value));
    }

    template<typename T, typename E>
    [[nodiscard]] constexpr ExpectedExt<T, E> make_unexpected(E error)
    {
        return ExpectedExt<T, E>(Unexpected<E>(std::move(error)));
    }

}   // namespace lbnl
