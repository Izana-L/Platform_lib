#pragma once



namespace Platform
{
    enum class Context_options
    {
        Automatic,
        X11,
        Waland,
        Headless
    };
    class Context
    {
        Context();
        Context(const Context&) = delete;
        Context(Context&&) noexcept = delete;
    };
}
