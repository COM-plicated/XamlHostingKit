# XamlHostingKit

XamlHostingKit is a System XAML (aka UWP XAML aka Windows XAML) hosting library for Desktop applications with smooth resizing, WebView support, backwards compatibility down to Windows 8.1, and more!

## Installation

[![XamlHostingKit](https://img.shields.io/nuget/v/XamlHostingKit?style=for-the-badge&label=COMplicated.XamlHostingKit&color=blue&link=https%3A%2F%2Fwww.nuget.org%2Fpackages%2FXamlHostingKit%2F)](https://www.nuget.org/packages/XamlHostingKit/)
[![XamlHostingKit.Static](https://img.shields.io/nuget/v/XamlHostingKit?style=for-the-badge&label=COMplicated.XamlHostingKit.Static&color=blue&link=https%3A%2F%2Fwww.nuget.org%2Fpackages%2FXamlHostingKit.Static%2F)](https://www.nuget.org/packages/XamlHostingKit.Static/)
[![XamlHostingKit.Static.DynCRT](https://img.shields.io/nuget/v/XamlHostingKit?style=for-the-badge&label=COMplicated.XamlHostingKit.Static.DynCRT&color=blue&link=https%3A%2F%2Fwww.nuget.org%2Fpackages%2FXamlHostingKit.Static.DynCRT%2F)](https://www.nuget.org/packages/XamlHostingKit.Static.DynCRT/)

## Features

### Broad Windows Version Support

#### Windows 11

<img width="1920" height="1080" alt="Windows 11" src="https://github.com/user-attachments/assets/333bdf8d-6825-4ce4-94b5-1ef00f9580bd" />

#### Windows 10 RTM (Build 10240)

<img width="1727" height="1014" alt="Windows 10 RTM" src="https://github.com/user-attachments/assets/9cd3b161-4323-47f5-aad9-ad0e022a6506" />

#### Windows 8.1 (Build 9600)

<img width="1660" height="1044" alt="Windows 8.1" src="https://github.com/user-attachments/assets/16e77ded-fa61-4dd2-9ce9-546a12a5b6d2" />

### Smooth Resizing Support (Build 15063+) *[Enabled By Default -> `XamlConfig.EnableSmoothResize`]*

https://github.com/user-attachments/assets/cb654547-d3b7-442a-848c-250bab53d760

### WebView (Edge Legacy) Support *[Enabled By Default -> `XamlConfig.EnableWebView`]*

<img width="1424" height="776" alt="WebView (Edge Legacy)" src="https://github.com/user-attachments/assets/f3acfd8b-f15a-4cec-b192-31a8dc1852de" />

The video seen in images above is also playing inside a WebView.

> [!NOTE]
> - WebView2 is also supported.
> - WebView uses **Immersive Internet Explorer** (**Trident**) when running on Windows 8.1 instead of **Edge Legacy**.

### Static Version

XamlHostingKit provides 2 static versions of the library:
- `XamlHostingKit.Static` - A Static CRT version of the library that is compatible with both HybridCRT and Static CRT applications. This version is recommended for most users.
- `XamlHostingKit.Static.DynCRT` - A Dynamic CRT version of the library that is compatible with Dynamic CRT applications only.

Activation can be either handled via a custom activation handler that the library installs or via Detours hooks.

To start using the static library in your C++ application reference the desired variant's NuGet package then add the following lines near the start of your entrypoint C++ file (e.g. `main.cpp` or `App.cpp`):
```cpp
#define XHK_OVERRIDE_ACTIVATION_HANDLER // uses C++/WinRT's built-in activation handler (winrt_activation_handler)
// OR
//#define XHK_USE_ACTIVATION_HOOKS      // detours RoGetActivationFactory and RoActivateInstance
#include <xhk/xhk.h>
```

> [!NOTE]
> - `XHK_OVERRIDE_ACTIVATION_HANDLER` is only supported for C++/WinRT applications, while `XHK_USE_ACTIVATION_HOOKS` is supported for all C and C++ applications.
> - You can check `xhk.h` for the rest of the flags that can be defined to customize the library's behavior and the enabled helpers.

`xhk.h` also provides C++/WinRT & WRL activation helpers and also pure C APIs for manual activation if you want to avoid using the built-in activation handler or Detours hooks. 

To start using the static library in your C# application simply just reference the desired variant's NuGet package, this would automatically install the activation handler.

If you want to use the Detours hooks instead then add the following property in your .csproj file:
```xml
<PropertyGroup>
  <XHKUseActivationHooks>true</XHKUseActivationHooks>
</PropertyGroup>
```

> [!NOTE]
> In C# applications the static library is only used on publishing with NativeAOT, otherwise the dynamic library would (automatically) be used instead.

### Other Miscellaneous Features

- Embedded PRI support (through `XamlApplication.Start(ApplicationInitializationCallback initCallback, IBuffer priBuffer)`), as well as support for loading PRI from a custom path (through `XamlApplication.Start(ApplicationInitializationCallback initCallback, string priPath)`).
- [Touchpad Awareness](https://learn.microsoft.com/en-us/windows/win32/input-precisiontouchpad/precision-touchpad-portal) support (on all supported builds, including Windows 8.1) ***[Enabled By Default -> `XamlConfig.EnableTouchpadAwareness`]***
- `ms-appx-web:///` protocol support ***[Disabled By Default -> `XamlConfig.EnableMsAppxWebProtocolSupport`]***
- Arbitrary paths support for the `ms-appx-web:///` protocol ***[Disabled By Default -> `XamlConfig.EnableArbitraryPathsInMsAppxWeb`]***
- Removal of the GDI redirection layer, which allows performant/efficient window transparency ***[Enabled By Default -> `XamlConfig.DisableRedirectionLayer`]***

## Samples

You can find a simple XamlHostingKit C# sample [here](https://github.com/COM-plicated/XamlHostingKit/tree/master/Samples/XamlHostingKit.ManagedSample).

We will be adding more samples in the future.

## Notes

- Requires [Update for Universal C Runtime](https://support.microsoft.com/en-us/servicing/os/windows/2020/04/update-for-universal-c-runtime-in-windows) on **Windows 8.1** and **Windows RT 8.1**.

> [!WARNING]
> The `Windows.UI.Composition` API is currently not usable on **Build 14393 (Windows 10 Anniversary Update: 1607)** and older unless the process is running under **AppContainer**, we are working on a solution.
