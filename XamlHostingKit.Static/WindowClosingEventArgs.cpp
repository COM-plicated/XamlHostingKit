#include "pch.h"
#include "WindowClosingEventArgs.h"
#include "WindowClosingEventArgs.g.cpp"

namespace winrt::XamlHostingKit::implementation
{
    bool WindowClosingEventArgs::Cancel() const noexcept
    {
        return m_cancelled;
    }

    void WindowClosingEventArgs::Cancel(bool value) noexcept
    {
        m_cancelled = value;
    }
}
