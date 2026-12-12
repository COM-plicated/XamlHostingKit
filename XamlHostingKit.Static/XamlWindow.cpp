#include "pch.h"
#include "XamlWindow.h"
#include "XamlWindow.g.cpp"

#include <dwmapi.h>
#include <shellapi.h>
#include "XamlConfig.h"
#include "LegacyNonImmersiveView.h"
#include <CoreWindow.h>
#include "Features.h"
#include "XamlApplication.h"
#include "WindowClosingEventArgs.h"
#include <Effects/MaterialHelpers.h>

#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <winrt/Windows.UI.Xaml.Media.h>

namespace winrt::XamlHostingKit::implementation
{
    using namespace winrt::Windows::UI::Xaml::Controls;
    using namespace winrt::Windows::UI::Xaml::Hosting;
    using namespace winrt::Windows::UI::Xaml::Media;

    thread_local XamlWindow* XamlWindow::s_currentWindow = nullptr;

    XamlWindow::XamlWindow(winrt::XamlHostingKit::WindowCreationOptions const& options, bool isMain)
        : m_isMain(isMain)
    {
        static const auto className = RegisterWindowClass(WndProc);

        m_title = options.Title();
        m_styles = options.Styles();
        m_extendedStyles = options.ExtendedStyles();

        BOOL dwmFrameEnabled = TRUE;
        if (FAILED(DwmIsCompositionEnabled(&dwmFrameEnabled))) [[unlikely]]
        {
            dwmFrameEnabled = FALSE;
        }

        //EnableMouseInPointer(TRUE);

        if (XamlConfig::s_enableTouchpadAwareness) [[likely]]
        {
            if (RegisterTouchpadCapableThreadMethod) [[unlikely]]
            {
                LOG_LAST_ERROR_IF(!RegisterTouchpadCapableThreadMethod(TRUE));
            }
            else if (NtUserRegisterTouchPadCapable) [[likely]]
            {
                LOG_LAST_ERROR_IF(!NtUserRegisterTouchPadCapable(TRUE));
            }
            else if (RegisterTouchPadCapable)
            {
                LOG_LAST_ERROR_IF(!RegisterTouchPadCapable(TRUE));
            }
            else [[unlikely]]
            {
                LOG_HR_MSG(E_FAIL, "Touchpad awareness cannot be enabled due to neither RegisterTouchpadCapableThread function nor NtUserRegisterTouchPadCapable function being found on the current OS environment.");
            }
        }

        auto left = CW_USEDEFAULT;
        auto top = CW_USEDEFAULT;
        auto width = CW_USEDEFAULT;
        auto height = CW_USEDEFAULT;

        auto optLeft = options.Left();
        auto optTop = options.Top();
        auto optWidth = options.Width();
        auto optHeight = options.Height();
        auto hasLeft = optLeft != nullptr;
        auto hasTop = optTop != nullptr;
        auto hasWidth = optWidth != nullptr;
        auto hasHeight = optHeight != nullptr;

        auto styles = static_cast<uint32_t>(m_styles) & ~WS_VISIBLE;
        auto extendedStyles = dwmFrameEnabled ?
            static_cast<uint32_t>(m_extendedStyles) :
            (static_cast<uint32_t>(m_extendedStyles) & ~(WS_EX_NOREDIRECTIONBITMAP | WS_EX_DLGMODALFRAME));

        if (hasLeft || hasTop || hasWidth || hasHeight) [[unlikely]]
        {
            uint32_t dpi = 96;
            float scale = 1.0f;
            POINT offset = { 0 };

            if (auto region = options.DisplayRegion())
            {
                Helpers::GetDisplayRegionInfo(region, &offset, &dpi);
                scale = dpi / 96.0f;
            }
            else
            {
                HMONITOR monitor;
                if (auto value = options.MonitorHandle())
                {
                    monitor = reinterpret_cast<HMONITOR>(value.Value().Value);
                }
                else
                {
                    STARTUPINFOW si { sizeof(STARTUPINFOW) };
                    GetStartupInfoW(&si);

                    if (si.dwFlags & STARTF_USEPOSITION)
                    {
                        monitor = MonitorFromPoint(
                            {
                                static_cast<long>(si.dwX),
                                static_cast<long>(si.dwY)
                            },
                            MONITOR_DEFAULTTONEAREST);
                    }
                    else
                    {
                        monitor = MonitorFromPoint({ 0 }, MONITOR_DEFAULTTOPRIMARY);
                    }
                }

                GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpi, &dpi);
                scale = dpi / 96.0f;

                MONITORINFO mi { sizeof(MONITORINFO) };
                GetMonitorInfoW(monitor, &mi);

                offset = { mi.rcWork.left, mi.rcWork.top };
            }

            RECT rc = { 0 };
            Helpers::AdjustWindowRectExForDpi(&rc, styles, false, extendedStyles, dpi);

            if (hasLeft)
                left = static_cast<int>(optLeft.Value() * scale) + offset.x;

            if (hasTop)
                top = static_cast<int>(optTop.Value() * scale) + offset.y;

            if (hasWidth)
                width = static_cast<int>(optWidth.Value() * scale) + (rc.right - rc.left);

            if (hasHeight)
                height = static_cast<int>(optHeight.Value() * scale) + (rc.bottom - rc.top);
        }

        winrt::check_pointer(m_hwnd = CreateWindowExW(
            extendedStyles,
            className,
            m_title.c_str(),
            styles,
            left,
            top,
            width,
            height,
            NULL,
            NULL,
            GetModuleHandleW(nullptr),
            nullptr));

        if (Helpers::OSBuild >= 10041u) [[likely]]
        {
            winrt::check_hresult(PrivateCreateCoreWindow(
                IMMERSIVE_HOSTED,
                L"",
                0, 0, 0, 0,
                0,
                m_hwnd,
                winrt::guid_of<ICoreWindow>(),
                winrt::put_abi(m_coreWindow)));
        }
        else
        {
            winrt::check_hresult(PrivateCreateCoreWindowOld(
                IMMERSIVE_HOSTED,
                L"",
                0, 0, 0, 0,
                m_hwnd,
                winrt::guid_of<ICoreWindow>(),
                winrt::put_abi(m_coreWindow)));
        }

        winrt::com_ptr<ICoreWindowInterop> interop = m_coreWindow.as<ICoreWindowInterop>();
        winrt::check_hresult(interop->get_WindowHandle(&m_coreWindowHwnd));

        m_dispatcher = m_coreWindow.Dispatcher();

        if (Features::IsDispatcherQueueAvailable)
            m_dispatcherQueue = m_coreWindow.DispatcherQueue();

        SetPropW(m_hwnd, XHK_WINDOW_OBJECT_PROP, this);

        if (XamlConfig::s_enableTouchpadAwareness && RegisterTouchpadCapableWindowMethod) [[unlikely]]
        {
            RegisterTouchpadCapableWindowMethod(m_hwnd, TRUE);
            RegisterTouchpadCapableWindowMethod(m_coreWindowHwnd, TRUE);
        }

        /*if (SetWindowCompositionAttribute && Helpers::OSBuild >= 17763u) [[likely]]
        {
            ACCENT_POLICY policy { ACCENT_ENABLE_HOSTBACKDROP };

            WINDOWCOMPOSITIONATTRIBDATA data = { };
            data.Attrib = WINDOWCOMPOSITIONATTRIB::WCA_ACCENT_POLICY;
            data.pvData = &policy;
            data.cbData = sizeof(policy);

            LOG_LAST_ERROR_IF(!SetWindowCompositionAttribute(m_hwnd, &data));
            SetWindowCompositionAttribute(m_coreWindowHwnd, &data);
        }
        else
        {
            LOG_HR_MSG(E_FAIL, "Host Backrop cannot be enabled due to SetWindowCompositionAttribute function not being found on (or not compatible with) the current OS environment.");
        }*/

        ::IUnknown* pView = nullptr;
        if (auto cap2 = winrt::try_get_activation_factory<CoreApplication, ICoreApplicationPrivate2>()) [[likely]]
        {
            LOG_IF_FAILED(cap2->CreateNonImmersiveView((void**)&pView));
        }

        m_view = winrt::make<LegacyNonImmersiveView>(m_coreWindow, isMain && XamlConfig::s_setIsMainOnCoreAppView, pView)
            .as<winrt::Windows::ApplicationModel::Core::CoreApplicationView>();

        m_frameworkView = { };
        m_frameworkView.Initialize(m_view);
        m_frameworkView.SetWindow(m_coreWindow);
        m_systemWindow = Window::Current();

        if (auto wPriv = m_systemWindow.try_as<IWindowPrivate>()) [[likely]]
        {
            bool isTransparent = SUCCEEDED_LOG(wPriv->put_TransparentBackground(TRUE));

            if (XamlConfig::s_enableSmoothResize) [[likely]]
            {
                if (!LOG_LAST_ERROR_IF(!Helpers::EnableResizeSynchronization(m_hwnd, true))) [[likely]]
                {
                    LOG_LAST_ERROR_IF(!Helpers::EnableResizeSynchronization(m_coreWindowHwnd, true));

                    if (XamlConfig::s_ensureSmoothResizeSyncObject &&
                        Features::IsSetSynchronizationInfoAvailable) [[unlikely]]
                    {
                        if (Helpers::OSBuild >= 19041u || Helpers::OSBuild <= 16299u) [[likely]]
                        {
                            m_windowPrivate.attach(wPriv.detach());
                            m_isSyncObjEnabled = true;
                        }
                        else
                        {
                            if (Helpers::OSBuild >= 18362u) [[likely]]
                            {
                                if (Application::Current().try_as(m_applicationPrivate)) [[likely]]
                                {
                                    m_isSyncObjEnabled = true;
                                }
                            }
                            else if (Helpers::OSBuild >= 17134u)
                            {
                                if (Application::Current().try_as(m_applicationPrivateOld)) [[likely]]
                                {
                                    m_isSyncObjEnabled = true;
                                }
                            }
                        }
                    }
                }
            }

            if (Helpers::OSBuild >= 15009u) [[likely]]
            {
                if (SetWindowCompositionAttribute && Helpers::OSBuild >= 17763u) [[likely]]
                {
                    ACCENT_POLICY policy { ACCENT_ENABLE_HOSTBACKDROP };

                    WINDOWCOMPOSITIONATTRIBDATA data = { };
                    data.Attrib = WINDOWCOMPOSITIONATTRIB::WCA_ACCENT_POLICY;
                    data.pvData = &policy;
                    data.cbData = sizeof(policy);

                    LOG_LAST_ERROR_IF(!SetWindowCompositionAttribute(m_hwnd, &data));
                    SetWindowCompositionAttribute(m_coreWindowHwnd, &data);
                } 
                else if (isTransparent) [[likely]]
                {
                    if (!s_pInternalDebugInteropVtbl) [[unlikely]]
                    {
                        if (auto maps = Helpers::TryGetWrlCreatorMaps(XAMLModule.get())) [[likely]]
                        {
                            for (auto const& map : maps.value())
                            {
                                auto getRuntimeName = map->activationId.getRuntimeName;
                                if (getRuntimeName && map->getTrustLevel && std::wstring_view(getRuntimeName()) == L"InternalDebugInterop")
                                {
                                    unsigned int flags = 0;
                                    winrt::com_ptr<::IActivationFactory> factory;
                                    if (SUCCEEDED_LOG(map->factoryCreator(&flags, map, __uuidof(::IActivationFactory), reinterpret_cast<IUnknown**>(factory.put()))))
                                    {
                                        factory->AddRef(); // we are intentionally leaking because some builds have broken ref counting here

                                        std::call_once(s_heapHookedFlag, []()
                                        {
                                            s_heapHooked = SUCCEEDED_LOG(Helpers::XWinePatchImport(XAMLModule.get(), KernelBaseModule, "HeapAlloc", &HeapAllocHook)) &&
                                                           SUCCEEDED_LOG(Helpers::XWinePatchImport(XAMLModule.get(), KernelBaseModule, "HeapFree", &HeapFreeHook));
                                        });

                                        if (s_heapHooked) [[likely]]
                                        {
                                            s_catchHeapAllocation = true;

                                            winrt::com_ptr<::IUnknown> debugInterop;
                                            LOG_IF_FAILED_WITH_EXPECTED(factory->ActivateInstance(reinterpret_cast<::IInspectable**>(debugInterop.put())), E_NOTIMPL);
                                            s_pInternalDebugInteropVtbl = (void**)s_catchedHeapAllocationValue;
                                        }
                                    }

                                    break;
                                }
                            }
                        }
                    }

                    if (s_pInternalDebugInteropVtbl) [[likely]]
                    {
                        m_dispatcher.RunAsync(CoreDispatcherPriority::Normal, []()
                        {
                            auto GetVisualRoot = (HRESULT(WINAPI*)(void* pThis, void** ppDO))(s_pInternalDebugInteropVtbl[33]);

                            DependencyObject obj { nullptr };
                            if (SUCCEEDED_LOG(GetVisualRoot(nullptr, winrt::put_abi(obj))))
                            {
                                winrt::com_ptr<IVisualPartner> visualPartner;
                                auto visual = ElementCompositionPreview::GetElementVisual(obj.as<UIElement>());

                                if (visual.try_as(visualPartner) ||
                                    SUCCEEDED_LOG((HRESULT)visual.as(IID_IVisualPartnerOld, visualPartner.put_void()))) [[likely]]
                                {
                                    auto brush = MaterialHelpers::CreateHostBackdropBrush(visual.Compositor()).as<ICompositionBrush>();
                                    LOG_IF_FAILED(visualPartner->SetWindowBackgroundTreatment(winrt::get_abi(brush)));
                                }
                            }
                        });
                    }
                }
            }
        }

        RECT clientRect { };
        GetClientRect(m_hwnd, &clientRect);

        SetParent(m_coreWindowHwnd, m_hwnd);
        SetWindowLongW(m_coreWindowHwnd, GWL_STYLE, WS_CHILD | WS_VISIBLE);
        SetWindowPos(m_coreWindowHwnd, NULL, 0, 0, clientRect.right - clientRect.left, clientRect.bottom - clientRect.top, SWP_NOZORDER | SWP_SHOWWINDOW | SWP_NOACTIVATE);

        s_currentWindow = this;
    }

    DECLSPEC_ALLOCATOR LPVOID WINAPI XamlWindow::HeapAllocHook(HANDLE hHeap, DWORD dwFlags, SIZE_T dwBytes)
    {
        auto value = HeapAlloc(hHeap, dwFlags, dwBytes);

        if (s_catchHeapAllocation) [[unlikely]]
        {
            s_catchHeapAllocation = false;
            s_catchedHeapAllocation = value;
        }

        return value;
    }

    BOOL WINAPI XamlWindow::HeapFreeHook(HANDLE hHeap, DWORD dwFlags, _Frees_ptr_opt_ LPVOID lpMem)
    {
        #pragma warning(push)
        #pragma warning(disable: 6001 6011)

        if (s_catchedHeapAllocation == lpMem) [[unlikely]]
        {
            s_catchedHeapAllocation = nullptr;
            s_catchedHeapAllocationValue = *(void**)lpMem;
        }

        #pragma warning(pop)

        return HeapFree(hHeap, dwFlags, lpMem);
    }

    winrt::XamlHostingKit::XamlWindow XamlWindow::Current()
    {
        if (auto window = s_currentWindow) [[likely]]
        {
            return *window;
        }

        return nullptr;
    }

    hstring XamlWindow::Title()
    {
        return m_title;
    }

    void XamlWindow::Title(hstring const& value)
    {
        m_title = value;
        SetWindowTextW(m_hwnd, value.c_str());
    }

    winrt::Windows::Foundation::Rect XamlWindow::Bounds()
    {
        RECT rect { };
        if (!IsIconic(m_hwnd)) [[likely]]
        {
            GetWindowRect(m_hwnd, &rect);
        }
        else
        {
            WINDOWPLACEMENT placement;
            placement.length = sizeof(WINDOWPLACEMENT);
            GetWindowPlacement(m_hwnd, &placement);
            rect = placement.rcNormalPosition;
        }

        auto dpi = Helpers::GetDpiScaleForWindow(m_hwnd);

        return
        {
            static_cast<float>(rect.left) / dpi,
            static_cast<float>(rect.top) / dpi,
            static_cast<float>(rect.right - rect.left) / dpi,
            static_cast<float>(rect.bottom - rect.top) / dpi
        };
    }

    WindowStyles XamlWindow::Styles()
    {
        return m_styles;
    }

    void XamlWindow::Styles(WindowStyles const& value)
    {
        SetWindowLongPtrW(m_hwnd, GWL_STYLE, static_cast<uint32_t>(value));
        m_styles = static_cast<WindowStyles>(GetWindowLongPtrW(m_hwnd, GWL_STYLE));
    }

    WindowExtendedStyles XamlWindow::ExtendedStyles()
    {
        return m_extendedStyles;
    }

    void XamlWindow::ExtendedStyles(WindowExtendedStyles const& value)
    {
        SetWindowLongPtrW(m_hwnd, GWL_EXSTYLE, static_cast<uint32_t>(value));
        m_extendedStyles = static_cast<WindowExtendedStyles>(GetWindowLongPtrW(m_hwnd, GWL_EXSTYLE));
    }

    float winrt::XamlHostingKit::implementation::XamlWindow::MinWidth() const
    {
        return m_minWidth;
    }

    void winrt::XamlHostingKit::implementation::XamlWindow::MinWidth(float value)
    {
        Helpers::ThrowIfValueIsNotZeroOrPositive(value);
        m_minWidth = value;
    }

    float winrt::XamlHostingKit::implementation::XamlWindow::MinHeight() const
    {
        return m_minHeight;
    }

    void winrt::XamlHostingKit::implementation::XamlWindow::MinHeight(float value)
    {
        Helpers::ThrowIfValueIsNotZeroOrPositive(value);
        m_minHeight = value;
    }

    float winrt::XamlHostingKit::implementation::XamlWindow::MaxWidth() const
    {
        return m_maxWidth;
    }

    void winrt::XamlHostingKit::implementation::XamlWindow::MaxWidth(float value)
    {
        Helpers::ThrowIfValueIsNotZeroOrPositive(value);
        m_maxWidth = value;
    }

    float winrt::XamlHostingKit::implementation::XamlWindow::MaxHeight() const
    {
        return m_maxHeight;
    }

    void winrt::XamlHostingKit::implementation::XamlWindow::MaxHeight(float value)
    {
        Helpers::ThrowIfValueIsNotZeroOrPositive(value);
        m_maxHeight = value;
    }

    bool XamlWindow::IsVisible()
    {
        return IsWindowVisible(m_hwnd) != FALSE;
    }

    winrt::Windows::UI::WindowId XamlWindow::WindowHandle()
    {
        return { (uint64_t)m_hwnd };
    }

    winrt::Windows::UI::Xaml::Window XamlWindow::SystemWindow()
    {
        return m_systemWindow;
    }

    winrt::Windows::ApplicationModel::Core::CoreApplicationView XamlWindow::CoreApplicationView()
    {
        return m_view;
    }

    winrt::Windows::UI::Core::CoreDispatcher XamlWindow::Dispatcher()
    {
        return m_dispatcher;
    }

    winrt::Windows::System::DispatcherQueue XamlWindow::DispatcherQueue()
    {
        return m_dispatcherQueue;
    }

    winrt::Windows::UI::Core::CoreWindow XamlWindow::CoreWindow()
    {
        return m_coreWindow;
    }

    winrt::Windows::UI::Composition::Compositor XamlWindow::Compositor()
    {
        if (auto window3 = m_systemWindow.try_as<IWindow3>()) [[likely]]
            return window3.Compositor();

        return nullptr;
    }

    winrt::Windows::UI::UIContext XamlWindow::UIContext()
    {
        if (auto window4 = m_systemWindow.try_as<IWindow4>()) [[likely]]
            return window4.UIContext();

        return nullptr;
    }

    winrt::Windows::UI::Xaml::UIElement XamlWindow::Content()
    {
        return m_systemWindow.Content();
    }

    void XamlWindow::Content(winrt::Windows::UI::Xaml::UIElement const& value)
    {
        m_systemWindow.Content(value);
    }

    void XamlWindow::Show()
    {
        ShowWindow(m_hwnd, SW_SHOW);
        SetForegroundWindow(m_hwnd);
        SetActiveWindow(m_coreWindowHwnd);
        SetActiveWindow(m_hwnd);
    }

    void XamlWindow::Hide()
    {
        ShowWindow(m_hwnd, SW_HIDE);
    }

    void XamlWindow::Close()
    {
        PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
    }

    void XamlWindow::Move(winrt::Windows::Foundation::Point const& topleft)
    {
        Move(topleft.X, topleft.Y);
    }

    void XamlWindow::Move(winrt::Windows::Foundation::Point const& topleft, winrt::Windows::Graphics::DisplayId const& monitorHandle)
    {
        Move(topleft.X, topleft.Y, monitorHandle);
    }

    void XamlWindow::Move(winrt::Windows::Foundation::Point const& topleft, winrt::Windows::UI::WindowManagement::DisplayRegion const& displayRegion)
    {
        Move(topleft.X, topleft.Y, displayRegion);
    }

    void XamlWindow::Move(float left, float top)
    {
        auto scale = Helpers::GetDpiScaleForWindow(m_hwnd);
        auto targetLeft = static_cast<int>(left * scale);
        auto targetTop = static_cast<int>(top * scale);

        MoveImpl(targetLeft, targetTop);
    }

    void XamlWindow::Move(float left, float top, winrt::Windows::Graphics::DisplayId const& monitorHandle)
    {
        auto monitor = reinterpret_cast<HMONITOR>(monitorHandle.Value);

        MONITORINFO mi { sizeof(MONITORINFO) };
        GetMonitorInfoW(monitor, &mi);

        uint32_t dpi = 96;
        GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpi, &dpi);

        auto scale = dpi / 96.0f;
        auto targetLeft = static_cast<int>(left * scale + mi.rcWork.left);
        auto targetTop = static_cast<int>(top * scale + mi.rcWork.top);

        MoveImpl(targetLeft, targetTop);
    }

    void XamlWindow::Move(float left, float top, winrt::Windows::UI::WindowManagement::DisplayRegion const& displayRegion)
    {
        uint32_t dpi = 96;
        POINT offset = { 0 };
        Helpers::GetDisplayRegionInfo(displayRegion, &offset, &dpi);
        auto scale = dpi / 96.0f;

        auto targetLeft = static_cast<int>(left * scale + offset.x);
        auto targetTop = static_cast<int>(top * scale + offset.y);

        MoveImpl(targetLeft, targetTop);
    }

    void XamlWindow::Resize(winrt::Windows::Foundation::Size const& size)
    {
        Resize(size.Width, size.Height);
    }

    void XamlWindow::Resize(float width, float height)
    {
        auto dpi = Helpers::GetDpiForWindow(m_hwnd);
        auto scale = dpi / 96.0f;

        RECT rc = { 0 };
        Helpers::AdjustWindowRectExForDpi(&rc,
                                          GetWindowLongW(m_hwnd, GWL_STYLE),
                                          false,
                                          GetWindowLongW(m_hwnd, GWL_EXSTYLE),
                                          dpi);

        auto scaledWidth = static_cast<int>(width * scale) + rc.right - rc.left;
        auto scaledHeight = static_cast<int>(height * scale) + rc.bottom;

        //if (m_titleBar->ExtendViewIntoTitleBar())
        //{
        //    scaledHeight += static_cast<int>(std::ceil(1 * scale));
        //}
        //else
        {
            scaledHeight += -rc.top;
        }

        if (!IsZoomed(m_hwnd) && !IsIconic(m_hwnd)) [[likely]]
        {
            SetWindowPos(m_hwnd, NULL, 0, 0, scaledWidth, scaledHeight, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        else
        {
            WINDOWPLACEMENT wp { sizeof(WINDOWPLACEMENT) };
            GetWindowPlacement(m_hwnd, &wp);

            wp.rcNormalPosition.right = static_cast<LONG>(wp.rcNormalPosition.left + scaledWidth);
            wp.rcNormalPosition.bottom = static_cast<LONG>(wp.rcNormalPosition.top + scaledHeight);
            SetWindowPlacement(m_hwnd, &wp);
        }
    }

    winrt::event_token XamlWindow::VisibilityChanged(winrt::Windows::Foundation::TypedEventHandler<winrt::XamlHostingKit::XamlWindow, bool> const& handler)
    {
        return m_visibilityChanged.add(handler);
    }

    void XamlWindow::VisibilityChanged(winrt::event_token const& token) noexcept
    {
        m_visibilityChanged.remove(token);
    }

    winrt::event_token XamlWindow::Closing(winrt::Windows::Foundation::TypedEventHandler<winrt::XamlHostingKit::XamlWindow, winrt::XamlHostingKit::WindowClosingEventArgs> const& handler)
    {
        return m_closing.add(handler);
    }

    void XamlWindow::Closing(winrt::event_token const& token) noexcept
    {
        m_closing.remove(token);
    }

    void XamlWindow::RunMessageLoop()
    {
        try
        {
            m_frameworkView.Run();

            if (!XamlConfig::s_disableEarlyXamlShutdown) [[likely]]
            {
                m_frameworkView.Uninitialize();
            }
        }
        catch (...)
        {
            // This is a workaround for a bug in build 16299 where FrameworkView::Run would return E_INVALIDARG
            // on shutdown when trying to remove the internal RootScrollViewer.
            // TODO: figure out the actual reason why that fails and fix it.
            // NOTE: it seems like the CDependencyObject::Leave call (its CContentControl::LeaveImpl call)
            // is failing with E_INVALIDARG (inside VisualTree::RemoveRootScrollViewer).

            if (!m_isDestroyed) [[unlikely]]
            {
                throw;
            }
        }

        XamlApplication::RemoveWindow(*this, m_isAppClosing);
    }

    void XamlWindow::Close(bool isAppClosing)
    {
        m_isAppClosing = isAppClosing;
        Close();
    }

    HRESULT XamlWindow::get_WindowHandle(HWND* hwnd)
    {
        if (hwnd == nullptr) [[unlikely]]
        {
            return E_POINTER;
        }

        *hwnd = m_hwnd;
        return S_OK;
    }

    void XamlWindow::MoveImpl(int left, int top)
    {
        if (!IsZoomed(m_hwnd) && !IsIconic(m_hwnd)) [[likely]]
        {
            SetWindowPos(m_hwnd, NULL, left, top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        else
        {
            WINDOWPLACEMENT wp;
            wp.length = sizeof(WINDOWPLACEMENT);
            GetWindowPlacement(m_hwnd, &wp);

            LONG width = wp.rcNormalPosition.right - wp.rcNormalPosition.left;
            LONG height = wp.rcNormalPosition.bottom - wp.rcNormalPosition.top;

            wp.rcNormalPosition.left = left;
            wp.rcNormalPosition.top = top;
            wp.rcNormalPosition.right = left + width;
            wp.rcNormalPosition.bottom = top + height;
            SetWindowPlacement(m_hwnd, &wp);
        }
    }

    LPCWSTR const XamlWindow::RegisterWindowClass(WNDPROC wndProc)
    {
        const auto constexpr className = L"COMplicated.XamlHostingKit.Window";

        WNDCLASSEXW wcex = { };
        wcex.cbSize = sizeof(WNDCLASSEXW);
        wcex.style = XamlConfig::s_disableRedirectionLayer ? NULL : CS_HREDRAW | CS_VREDRAW;
        wcex.lpfnWndProc = wndProc;
        wcex.hInstance = GetModuleHandleW(nullptr);
        wcex.lpszClassName = className;

        ExtractIconExW(Helpers::GetExecutablePath(), 0, s_iconLarge.put(), s_iconSmall.put(), 1);
        wcex.hIcon = s_iconLarge.get();
        wcex.hIconSm = s_iconSmall.get();

        if (!RegisterClassExW(&wcex)) [[unlikely]]
        {
            throw winrt::hresult_error(HRESULT_FROM_WIN32(GetLastError()), L"Failed to register window class");
        }

        return className;
    }

    LRESULT XamlWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        auto _this = reinterpret_cast<XamlWindow*>(GetPropW(hwnd, XHK_WINDOW_OBJECT_PROP));

        if (msg == WM_CREATE)
        {
            Helpers::EnableDarkModeSupport(hwnd);
            Helpers::EnsureTitleBarTheme(hwnd);
        }
        else if (msg == WM_SETTINGCHANGE)
        {
            if ((BOOL)lParam && wcscmp((wchar_t*)lParam, L"ImmersiveColorSet") == 0)
                Helpers::EnsureTitleBarTheme(hwnd);

            if (_this) [[likely]]
            {
                SendMessageW(_this->m_coreWindowHwnd, msg, wParam, lParam);
            }
        }
        else if (msg == WM_DESTROY)
        {
            RemovePropW(hwnd, XHK_WINDOW_OBJECT_PROP);

            if (_this) [[likely]]
            {
                _this->m_isDestroyed = true;
            }

            s_currentWindow = nullptr;
            PostQuitMessage(0);

            /*if (_this) [[likely]]
            {
                try
                {
                    _this->m_dispatcher.StopProcessEvents();
                }
                catch (...) { }
            }*/
        }
        else if (_this)
        {
            if (msg == WM_SIZE)
            {
                if (_this->m_isSyncObjEnabled) [[unlikely]]
                {
                    if (_this->m_windowPrivate) [[likely]]
                    {
                        if (HANDLE syncHandle = Helpers::GetResizeSynchronizationObject(hwnd)) [[likely]]
                        {
                            _this->m_windowPrivate->SetSynchronizationInfo((uint64_t)syncHandle, (uint64_t)hwnd);
                            CloseHandle(syncHandle);
                        }
                    }
                    else if (_this->m_applicationPrivate)
                    {
                        _this->m_applicationPrivate->SetSynchronizationWindow((uint64_t)hwnd);
                    }
                    else if (_this->m_applicationPrivateOld)
                    {
                        _this->m_applicationPrivateOld->SetSynchronizationWindow((uint64_t)hwnd);
                    }
                }

                SetWindowPos(_this->m_coreWindowHwnd, NULL, 0, 0, LOWORD(lParam), HIWORD(lParam), SWP_NOZORDER | SWP_SHOWWINDOW | SWP_NOACTIVATE);
                SendMessageW(_this->m_coreWindowHwnd, msg, wParam, lParam);           
            }
            else if (msg == WM_SHOWWINDOW && _this->m_visibilityChanged)
            {
                _this->AddRef();
                _this->m_dispatcher.RunAsync(CoreDispatcherPriority::Normal, [=]()
                {
                    auto cleanup = wil::scope_exit([_this]() { _this->Release(); });
                    _this->m_visibilityChanged(*_this, wParam != FALSE);
                });
            }
            else if (msg == WM_SETFOCUS)
            {
                SetFocus(_this->m_coreWindowHwnd);
            }
            else if (msg == WM_THEMECHANGED || msg == WM_ACTIVATE)
            {
                SendMessageW(_this->m_coreWindowHwnd, msg, wParam, lParam);
            }
            else if (msg == WM_DWMNCRENDERINGCHANGED)
            {
                SetWindowLongW(hwnd, GWL_EXSTYLE, (BOOL)wParam ?
                    static_cast<uint32_t>(_this->ExtendedStyles()) :
                    static_cast<uint32_t>(_this->ExtendedStyles()) &~ (WS_EX_NOREDIRECTIONBITMAP | WS_EX_DLGMODALFRAME));
            }
            else if (msg == WM_GETMINMAXINFO)
            {
                auto mmi = reinterpret_cast<MINMAXINFO*>(lParam);
                auto dpi = Helpers::GetDpiForWindow(hwnd);
                auto scale = dpi / 96.0f;
                auto minWidth = static_cast<LONG>(_this->m_minWidth * scale);
                auto minHeight = static_cast<LONG>(_this->m_minHeight * scale);
                auto maxWidth = static_cast<LONG>(_this->m_maxWidth * scale);
                auto maxHeight = static_cast<LONG>(_this->m_maxHeight * scale);

                RECT rc = { 0 };
                Helpers::AdjustWindowRectExForDpi(&rc, GetWindowLongW(hwnd, GWL_STYLE), false, GetWindowLongW(hwnd, GWL_EXSTYLE), dpi);

                if (minWidth > 0)
                    mmi->ptMinTrackSize.x = minWidth + rc.right - rc.left;

                if (minHeight > 0)
                {
                    //if (_this->m_titleBar->ExtendViewIntoTitleBar())
                    //{
                    //    mmi->ptMinTrackSize.y = minHeight + rc.bottom + static_cast<LONG>(std::ceil(1 * scale));
                    //}
                    //else
                    {
                        mmi->ptMinTrackSize.y = minHeight + rc.bottom - rc.top;
                    }
                }

                if (maxWidth > 0)
                    mmi->ptMaxTrackSize.x = maxWidth + rc.right - rc.left;

                if (maxHeight > 0)
                    mmi->ptMaxTrackSize.y = maxHeight + rc.bottom - rc.top;

                return 0;
            }
            else if (msg == WM_CLOSE && _this->m_closing)
            {
                if (_this->m_isWindowClosing)
                    return 0;

                _this->m_isWindowClosing = true;

                _this->AddRef();
                _this->m_dispatcher.RunAsync(CoreDispatcherPriority::High, [=]() -> winrt::fire_and_forget
                {
                    auto _hwnd = hwnd;
                    auto cleanup = wil::scope_exit([_this]()
                    {
                        _this->m_isWindowClosing = false;
                        _this->Release();
                    });

                    auto args = winrt::make_self<WindowClosingEventArgs>();
                    _this->m_closing(*_this, *args);

                    co_await args->wait_for_deferrals();

                    if (!args->Cancel())
                    {
                        DestroyWindow(_hwnd);
                    }
                });

                return 0;
            }
        }

        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}
