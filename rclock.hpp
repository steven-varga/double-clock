#pragma once

#include "date.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <ostream>
#include <ratio>
#include <string>

namespace impl {

struct clock_t {
    using period = std::ratio<1>;
    using rep = double;
    using duration = std::chrono::duration<rep, period>;
    using time_point = std::chrono::time_point<clock_t>;

    static constexpr bool is_steady = false;
    static constexpr char na[] = "N/A";
    static constexpr date::sys_days epoch = date::year{1970} / date::month{1} / date::day{1};

    template <typename rep_t>
    static constexpr time_point nan() noexcept {
        return time_point{duration{std::numeric_limits<rep_t>::quiet_NaN()}};
    }

    template <typename duration_t>
    static constexpr std::chrono::time_point<std::chrono::system_clock, duration_t>
    to_sys(const time_point& from) noexcept {
        using out_rep_t = typename duration_t::rep;
        using epoch_ratio_t = std::ratio_divide<date::sys_days::period, period>;
        using scale_ratio_t = std::ratio_divide<period, typename duration_t::period>;

        constexpr auto epoch_scale = static_cast<rep>(epoch_ratio_t::num) / static_cast<rep>(epoch_ratio_t::den);
        constexpr auto duration_scale = static_cast<rep>(scale_ratio_t::num) / static_cast<rep>(scale_ratio_t::den);

        const auto seconds = from.time_since_epoch().count() + epoch_scale * epoch.time_since_epoch().count();
        const auto ticks = static_cast<out_rep_t>(seconds * duration_scale);
        return date::sys_time<duration_t>{duration_t{ticks}};
    }

    template <typename duration_t>
    static constexpr time_point from_sys(const date::sys_time<duration_t>& from) noexcept {
        using epoch_ratio_t = std::ratio_divide<date::sys_days::period, period>;
        using scale_ratio_t = std::ratio_divide<typename duration_t::period, period>;

        constexpr auto epoch_scale = static_cast<rep>(epoch_ratio_t::num) / static_cast<rep>(epoch_ratio_t::den);
        constexpr auto duration_scale = static_cast<rep>(scale_ratio_t::num) / static_cast<rep>(scale_ratio_t::den);

        const auto seconds = duration_scale * static_cast<rep>(from.time_since_epoch().count())
                           - epoch_scale * static_cast<rep>(epoch.time_since_epoch().count());
        return time_point{duration{seconds}};
    }

    static time_point now() noexcept {
        return from_sys(std::chrono::system_clock::now());
    }
};

} // namespace impl

template <class char_t, class traits_t, class duration_t>
std::basic_ostream<char_t, traits_t>& to_stream(
    std::basic_ostream<char_t, traits_t>& os,
    const char_t* fmt,
    const std::chrono::time_point<impl::clock_t, duration_t>& tp) {
    if (!std::isnan(tp.time_since_epoch().count())) {
        using sys_duration_t = std::chrono::duration<long, typename duration_t::period>;
        return date::to_stream(os, fmt, impl::clock_t::to_sys<sys_duration_t>(tp));
    }

    os << impl::clock_t::na;
    return os;
}

template <class char_t, class traits_t, class duration_t>
std::basic_ostream<char_t, traits_t>& operator<<(
    std::basic_ostream<char_t, traits_t>& os,
    const std::chrono::time_point<impl::clock_t, duration_t>& tp) {
    const char_t fmt[] = {'%', 'F', 'T', '%', 'T', 'Z', char_t{}};
    return to_stream(os, fmt, tp);
}

template <class duration_t, class char_t, class traits_t, class alloc_t = std::allocator<char_t>>
std::basic_istream<char_t, traits_t>& from_stream(
    std::basic_istream<char_t, traits_t>& is,
    const char_t* fmt,
    std::chrono::time_point<impl::clock_t, duration_t>& tp,
    std::basic_string<char_t, traits_t, alloc_t>* abbrev = nullptr,
    std::chrono::minutes* offset = nullptr) {
    std::chrono::system_clock::time_point sys_tp;
    date::from_stream(is, fmt, sys_tp, abbrev, offset);
    tp = impl::clock_t::from_sys(sys_tp);
    return is;
}
