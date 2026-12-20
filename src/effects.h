// Descripcion de los dos efectos Direct2D que compone Windows en la GPU.
#pragma once
#include "pch.h"

namespace fx
{
    namespace wge = winrt::Windows::Graphics::Effects;
    using winrt::Windows::Foundation::PropertyValue;
    using Interop = ABI::Windows::Graphics::Effects::IGraphicsEffectD2D1Interop;

    template <typename D>
    struct Effect : winrt::implements<D, wge::IGraphicsEffect, wge::IGraphicsEffectSource, Interop>
    {
        winrt::hstring name;
        winrt::hstring Name() const { return name; }
        void Name(winrt::hstring const& value) { name = value; }

        HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(LPCWSTR, UINT*,
            ABI::Windows::Graphics::Effects::GRAPHICS_EFFECT_PROPERTY_MAPPING*) noexcept override
        {
            return E_INVALIDARG; // no animamos ninguna propiedad
        }

    protected:
        static HRESULT Return(winrt::Windows::Foundation::IInspectable const& value,
            ABI::Windows::Foundation::IPropertyValue** out) noexcept
        {
            return value.as(__uuidof(ABI::Windows::Foundation::IPropertyValue), reinterpret_cast<void**>(out));
        }
        static HRESULT Return(wge::IGraphicsEffectSource const& value,
            ABI::Windows::Graphics::Effects::IGraphicsEffectSource** out) noexcept
        {
            return value.as(__uuidof(ABI::Windows::Graphics::Effects::IGraphicsEffectSource), reinterpret_cast<void**>(out));
        }
    };

    struct Blur : Effect<Blur>
    {
        wge::IGraphicsEffectSource source{ nullptr };
        float amount = 0;

        HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override { *id = CLSID_D2D1GaussianBlur; return S_OK; }
        HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override { *count = 1; return S_OK; }
        HRESULT STDMETHODCALLTYPE GetSource(UINT i, ABI::Windows::Graphics::Effects::IGraphicsEffectSource** out) noexcept override
        {
            return i == 0 ? Return(source, out) : E_BOUNDS;
        }
        HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override { *count = 3; return S_OK; }
        HRESULT STDMETHODCALLTYPE GetProperty(UINT i, ABI::Windows::Foundation::IPropertyValue** out) noexcept override try
        {
            switch (i)
            {
            case D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION: return Return(PropertyValue::CreateSingle(amount), out);
            case D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION: return Return(PropertyValue::CreateUInt32(D2D1_GAUSSIANBLUR_OPTIMIZATION_SPEED), out);
            case D2D1_GAUSSIANBLUR_PROP_BORDER_MODE: return Return(PropertyValue::CreateUInt32(D2D1_BORDER_MODE_HARD), out);
            }
            return E_BOUNDS;
        }
        catch (...) { return winrt::to_hresult(); }
    };

    // Pinta "top" encima de "bottom".
    struct Over : Effect<Over>
    {
        wge::IGraphicsEffectSource bottom{ nullptr }, top{ nullptr };

        HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override { *id = CLSID_D2D1Composite; return S_OK; }
        HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override { *count = 2; return S_OK; }
        HRESULT STDMETHODCALLTYPE GetSource(UINT i, ABI::Windows::Graphics::Effects::IGraphicsEffectSource** out) noexcept override
        {
            return i == 0 ? Return(bottom, out) : i == 1 ? Return(top, out) : E_BOUNDS;
        }
        HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override { *count = 1; return S_OK; }
        HRESULT STDMETHODCALLTYPE GetProperty(UINT i, ABI::Windows::Foundation::IPropertyValue** out) noexcept override try
        {
            return i == D2D1_COMPOSITE_PROP_MODE ? Return(PropertyValue::CreateUInt32(D2D1_COMPOSITE_MODE_SOURCE_OVER), out) : E_BOUNDS;
        }
        catch (...) { return winrt::to_hresult(); }
    };
}
