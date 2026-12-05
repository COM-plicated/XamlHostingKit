#pragma once
#include "WindowClosingEventArgs.g.h"

namespace winrt::XamlHostingKit::implementation
{
    struct WindowClosingEventArgs : WindowClosingEventArgsT<WindowClosingEventArgs>,
                                    winrt::deferrable_event_args<WindowClosingEventArgs>
    {
    private:
        bool m_cancelled = false;

    public:
        WindowClosingEventArgs() = default;

        bool Cancel() const noexcept;
        void Cancel(bool value) noexcept;
    };
}
