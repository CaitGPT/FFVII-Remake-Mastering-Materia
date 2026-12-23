// A stand-in for the {fmt} library, only so that UE4SS 4.0.0's headers compile. The mod never prints through UE4SS;
// the few inline uses in those headers are error texts, which come out here with their {} unfilled.
#pragma once
#include <string>
#include <string_view>

namespace fmt
{
    template <class C> struct buffered_context {};
    struct no_args {};
    template <class Context = void, class... A> no_args make_format_args(A&&...) { return {}; }
    template <class C, class... A> std::basic_string<C> format(const C* text, A&&...) { return text; }
    template <class C, class... A> std::basic_string<C> format(std::basic_string_view<C> text, A&&...) { return std::basic_string<C>(text); }
    template <class C, class... A> std::basic_string<C> vformat(std::basic_string_view<C> text, A&&...) { return std::basic_string<C>(text); }
    template <class... A> void print(A&&...) {}
    namespace detail
    {
        template <class C> std::basic_string_view<C> to_string_view(std::basic_string_view<C> text) { return text; }
    }
}
