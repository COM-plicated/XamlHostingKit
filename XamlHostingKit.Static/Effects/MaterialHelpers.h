#pragma once

#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Composition.h>

#include "GaussianBlurEffect.h"

namespace winrt::XamlHostingKit
{
    using namespace winrt::Windows::UI::Composition;

    class MaterialHelpers
    {
    private:
        static const constexpr float HOSTBACKDROP_BLUR_RADIUS = 30.0f;

    public:
        inline static CompositionEffectBrush CreateHostBackdropBrush(Compositor const& compositor)
        {
            auto blurEffect = winrt::make_self<GaussianBlurEffect>();
            blurEffect->Source = CompositionEffectSourceParameter { L"source" };
            blurEffect->BlurAmount = HOSTBACKDROP_BLUR_RADIUS;

            auto brush = compositor.CreateEffectFactory(*blurEffect).CreateBrush();
            brush.SetSourceParameter(L"source", compositor.CreateBackdropBrush());
            return brush;
        }
    };
}