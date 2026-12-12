#pragma once

#include "d2d1effects.h"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Effects.h>
#include <windows.graphics.effects.interop.h>

namespace winrt::XamlHostingKit
{
	namespace awf = ABI::Windows::Foundation;
	namespace awge = ABI::Windows::Graphics::Effects;
	using namespace winrt::Windows::Graphics::Effects;

	struct GaussianBlurEffect : winrt::implements<GaussianBlurEffect, IGraphicsEffect, IGraphicsEffectSource, awge::IGraphicsEffectD2D1Interop>
	{
	private:
		winrt::hstring m_name = L"GaussianBlurEffect";

	public:
		// IGraphicsEffectD2D1Interop
		HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override;
		HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override;
		HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override;
		HRESULT STDMETHODCALLTYPE GetProperty(UINT index, awf::IPropertyValue** value) noexcept override;
		HRESULT STDMETHODCALLTYPE GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept override;
		HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override;

		// IGraphicsEffect
		winrt::hstring Name();
		void Name(winrt::hstring const& name);

		IGraphicsEffectSource Source;

		float BlurAmount = 3.0f;
		D2D1_BORDER_MODE BorderMode = D2D1_BORDER_MODE_SOFT;
		D2D1_GAUSSIANBLUR_OPTIMIZATION Optimization = D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED;
	};
}