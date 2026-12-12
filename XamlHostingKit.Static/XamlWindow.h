#pragma once
#include "XamlWindow.g.h"
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.WindowManagement.h>
#include "IWindowNative.h"
#include "Helpers.h"

namespace winrt::XamlHostingKit::implementation
{
    using namespace winrt::Windows::System;
    using namespace winrt::Windows::UI::Xaml;
    using namespace winrt::Windows::UI::Core;
    using namespace winrt::Windows::Foundation;
    using namespace winrt::Windows::ApplicationModel::Core;

    struct XamlWindow : XamlWindowT<XamlWindow, IWindowNative>
    {
    private:
        static thread_local XamlWindow* s_currentWindow;
        static const constexpr auto XHK_WINDOW_OBJECT_PROP = L"COMplicated.XamlHostingKit.WindowObject";

        inline static wil::unique_hicon s_iconSmall { nullptr };
        inline static wil::unique_hicon s_iconLarge { nullptr };

        inline static volatile bool  s_heapHooked     { };
        inline static std::once_flag s_heapHookedFlag { };

        inline static void** s_pInternalDebugInteropVtbl { nullptr };

        inline static thread_local bool  s_catchHeapAllocation        { false };
        inline static thread_local void* s_catchedHeapAllocation      { nullptr };
        inline static thread_local void* s_catchedHeapAllocationValue { nullptr };

        bool m_isMain { false };
        bool m_isSyncObjEnabled { false };
        bool m_isDestroyed { false };
        volatile bool m_isAppClosing { false };
        volatile bool m_isWindowClosing { false };
        HWND m_hwnd { nullptr };
        HWND m_coreWindowHwnd { nullptr };
        hstring m_title;
        WindowStyles m_styles { 0 };
        WindowExtendedStyles m_extendedStyles { 0 };
        float m_minWidth { 500.0f };
        float m_minHeight { 320.0f };
        float m_maxWidth { 0.0f };
        float m_maxHeight { 0.0f };
        Window m_systemWindow { nullptr };
        CoreApplicationView m_view { nullptr };
        CoreDispatcher m_dispatcher { nullptr };
        DispatcherQueue m_dispatcherQueue { nullptr };
        CoreWindow m_coreWindow { nullptr };
        FrameworkView m_frameworkView { nullptr };
        winrt::com_ptr<IWindowPrivate> m_windowPrivate { nullptr };
        winrt::com_ptr<IFrameworkApplicationPrivate> m_applicationPrivate { nullptr };
        winrt::com_ptr<IFrameworkApplicationPrivateOld> m_applicationPrivateOld { nullptr };
        winrt::event<winrt::Windows::Foundation::TypedEventHandler<winrt::XamlHostingKit::XamlWindow, bool>> m_visibilityChanged;
        winrt::event<winrt::Windows::Foundation::TypedEventHandler<winrt::XamlHostingKit::XamlWindow, winrt::XamlHostingKit::WindowClosingEventArgs>> m_closing;

        void MoveImpl(int left, int top);

        static LPCWSTR const RegisterWindowClass(WNDPROC wndProc);
        static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    public:


        XamlWindow() = default;
        XamlWindow(winrt::XamlHostingKit::WindowCreationOptions const& options, bool isMain = false);

        static winrt::XamlHostingKit::XamlWindow Current();

        hstring Title();
        void Title(hstring const& value);

        winrt::Windows::Foundation::Rect Bounds();

        WindowStyles Styles();
        void Styles(WindowStyles const& value);

        WindowExtendedStyles ExtendedStyles();
        void ExtendedStyles(WindowExtendedStyles const& value);

        float MinWidth() const;
        void MinWidth(float value);

        float MinHeight() const;
        void MinHeight(float value);

        float MaxWidth() const;
        void MaxWidth(float value);

        float MaxHeight() const;
        void MaxHeight(float value);

        bool IsVisible();
        winrt::Windows::UI::WindowId WindowHandle();
        winrt::Windows::UI::Xaml::Window SystemWindow();
        winrt::Windows::ApplicationModel::Core::CoreApplicationView CoreApplicationView();

        winrt::Windows::UI::Core::CoreDispatcher Dispatcher();
        winrt::Windows::System::DispatcherQueue DispatcherQueue();
        winrt::Windows::UI::Core::CoreWindow CoreWindow();
        winrt::Windows::UI::Composition::Compositor Compositor();
        winrt::Windows::UI::UIContext UIContext();

        winrt::Windows::UI::Xaml::UIElement Content();
        void Content(winrt::Windows::UI::Xaml::UIElement const& value);

        void Show();
        void Hide();
        void Close();

        void Move(winrt::Windows::Foundation::Point const& topleft);
        void Move(winrt::Windows::Foundation::Point const& topleft, winrt::Windows::Graphics::DisplayId const& monitorHandle);
        void Move(winrt::Windows::Foundation::Point const& topleft, winrt::Windows::UI::WindowManagement::DisplayRegion const& displayRegion);
        void Move(float left, float top);
        void Move(float left, float top, winrt::Windows::Graphics::DisplayId const& monitorHandle);
        void Move(float left, float top, winrt::Windows::UI::WindowManagement::DisplayRegion const& displayRegion);
        void Resize(winrt::Windows::Foundation::Size const& size);
        void Resize(float width, float height);

        winrt::event_token VisibilityChanged(winrt::Windows::Foundation::TypedEventHandler<winrt::XamlHostingKit::XamlWindow, bool> const& handler);
        void VisibilityChanged(winrt::event_token const& token) noexcept;

        winrt::event_token Closing(winrt::Windows::Foundation::TypedEventHandler<winrt::XamlHostingKit::XamlWindow, winrt::XamlHostingKit::WindowClosingEventArgs> const& handler);
        void Closing(winrt::event_token const& token) noexcept;

        HRESULT STDMETHODCALLTYPE get_WindowHandle(HWND* hwnd);

        void RunMessageLoop();
        void Close(bool isAppClosing);

        static DECLSPEC_ALLOCATOR LPVOID WINAPI HeapAllocHook(HANDLE hHeap, DWORD dwFlags, SIZE_T dwBytes);
        static BOOL WINAPI HeapFreeHook(HANDLE hHeap, DWORD dwFlags, _Frees_ptr_opt_ LPVOID lpMem);
    };
}

namespace winrt::XamlHostingKit::factory_implementation
{
    struct XamlWindow : XamlWindowT<XamlWindow, implementation::XamlWindow>
    {

    };
}
