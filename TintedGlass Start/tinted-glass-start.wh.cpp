// ==WindhawkMod==
// @id              tinted-glass-start
// @name            TintedGlass Start
// @description     Windows 11 开始菜单和搜索 · 精简首页、玻璃背景、透明度与文件夹同步
// @version         1.6.1
// @author          Local
// @include         StartMenuExperienceHost.exe
// @include         SearchHost.exe
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lcomctl32 -lole32 -loleaut32 -lruntimeobject
// ==/WindhawkMod==

// SPDX-License-Identifier: GPL-3.0-only
// 视觉参考 TintedGlass，布局路径参考 m417z 的 Start Menu Size。
// https://github.com/ramensoftware/windows-11-start-menu-styling-guide/tree/main/Themes/TintedGlass
// https://github.com/ramensoftware/windhawk-mods/blob/main/mods/start-menu-size.wh.cpp

// ==WindhawkModReadme==
/*
# TintedGlass Start

在开始菜单直接打字即可进入搜索，搜索页保留输入框。请先停用其他修改开始菜单的模组。
高度使用逻辑像素，0 表示交给系统。宽度由每行图标数量计算，保存后重新打开开始菜单。
若固定应用显示不全，可适当加宽。搜索窗口跟随首页的实际尺寸。手机连接侧栏不计入宽度。
首行图标顶部间距为 -1 时自动对齐左右留白，并按上移量缩短；0 或正数表示指定距离。
使用 TintedGlass 的背景模糊和半透明调色。若模糊不可用，保留半透明色层。
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- columns: 6
  $name: 每行图标数量
  $description: 一行能够容纳的图标数量。固定参数为左右留白 65 px、单个图标宽度 32 px、单个图标高度 32 px，列间距 64 px。宽度按图标数量计算，默认 6，建议 4 到 10。
- height: 0
  $name: 开始菜单与搜索高度
  $description: 逻辑像素，0 跟随系统。建议从 720 开始，非零值最低 420，受屏幕工作区限制。
- topGap: -1
  $name: 首行图标顶部间距
  $description: 默认值 -1 使用自动模式，0 或正数指定图标上缘到玻璃面板上沿的逻辑像素数，仅作用于首页。自动模式会应用下方的上移量。
- autoTopOffset: 10
  $name: 自动模式顶部上移量
  $description: 仅在首行图标顶部间距为 -1 时生效。正数向上缩短，负数向下增加，单位为逻辑像素。默认 10。
- opacity: 50
  $name: 玻璃透明度（%）
  $description: 当前输入框数值就是已生效的百分比，范围 0 到 100。数值越低越透明，数值越高越不透明。默认 50，保存后立即刷新首页、文件夹、搜索页和任务栏搜索浮窗。
*/
// ==/WindhawkModSettings==

#include <windhawk_utils.h>
#undef GetCurrentTime
#include <initguid.h>
#include <d2d1_1.h>
#include <windows.graphics.effects.h>
#include <winrt/Windows.Graphics.Effects.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Data.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <atomic>
#include <cmath>
#include <vector>

// 源自 m417z 的 Windows 11 Start Menu Styler 1.8 中的 TranslucentTB 效果适配代码。
// 保留原有三个 Direct2D 效果接口，按 GPL-3.0 发布。未引入样式引擎或其他主题。
// https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-11-start-menu-styler.wh.cpp
// https://github.com/TranslucentTB/TranslucentTB/tree/release/ExplorerTAP
namespace wf = winrt::Windows::Foundation;
namespace wge = winrt::Windows::Graphics::Effects;
namespace wuc = winrt::Windows::UI::Composition;
namespace awge = ABI::Windows::Graphics::Effects;
// Blur background implementation, copied from TranslucentTB.
////////////////////////////////////////////////////////////////////////////////
// clang-format off
template <> inline constexpr winrt::guid winrt::impl::guid_v<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>{
    winrt::impl::guid_v<winrt::Windows::Foundation::IPropertyValue>
};

typedef enum MY_D2D1_GAUSSIANBLUR_OPTIMIZATION
{
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_SPEED = 0,
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED = 1,
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_QUALITY = 2,
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_FORCE_DWORD = 0xffffffff

} MY_D2D1_GAUSSIANBLUR_OPTIMIZATION;

// windows.graphics.effects.interop.h
#ifndef BUILD_WINDOWS
namespace ABI {
#endif
namespace Windows {
namespace Graphics {
namespace Effects {

typedef interface IGraphicsEffectSource                         IGraphicsEffectSource;
typedef interface IGraphicsEffectD2D1Interop                    IGraphicsEffectD2D1Interop;


typedef enum GRAPHICS_EFFECT_PROPERTY_MAPPING
{
    GRAPHICS_EFFECT_PROPERTY_MAPPING_UNKNOWN,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORX,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORY,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORZ,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORW,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RECT_TO_VECTOR4,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RADIANS_TO_DEGREES,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLORMATRIX_ALPHA_MODE,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR3,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR4
} GRAPHICS_EFFECT_PROPERTY_MAPPING;

//+-----------------------------------------------------------------------------
//
//  Interface:
//      IGraphicsEffectD2D1Interop
//
//  Synopsis:
//      An interface providing a Interop counterpart to IGraphicsEffect
//      and allowing for metadata queries.
//
//------------------------------------------------------------------------------

#undef INTERFACE
#define INTERFACE IGraphicsEffectD2D1Interop
DECLARE_INTERFACE_IID_(IGraphicsEffectD2D1Interop, IUnknown, "2FC57384-A068-44D7-A331-30982FCF7177")
{
    STDMETHOD(GetEffectId)(
        _Out_ GUID * id
        ) PURE;

    STDMETHOD(GetNamedPropertyMapping)(
        LPCWSTR name,
        _Out_ UINT * index,
        _Out_ GRAPHICS_EFFECT_PROPERTY_MAPPING * mapping
        ) PURE;

    STDMETHOD(GetPropertyCount)(
        _Out_ UINT * count
        ) PURE;

    STDMETHOD(GetProperty)(
        UINT index,
        _Outptr_ winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue> ** value
        ) PURE;

    STDMETHOD(GetSource)(
        UINT index,
        _Outptr_ IGraphicsEffectSource ** source
        ) PURE;

    STDMETHOD(GetSourceCount)(
        _Out_ UINT * count
        ) PURE;
};


} // namespace Effects
} // namespace Graphics
} // namespace Windows
#ifndef BUILD_WINDOWS
} // namespace ABI
#endif

template <> inline constexpr winrt::guid winrt::impl::guid_v<ABI::Windows::Graphics::Effects::IGraphicsEffectD2D1Interop>{
    0x2FC57384, 0xA068, 0x44D7, { 0xA3, 0x31, 0x30, 0x98, 0x2F, 0xCF, 0x71, 0x77 }
};


////////////////////////////////////////////////////////////////////////////////
// CompositeEffect.h
struct CompositeEffect : winrt::implements<CompositeEffect, wge::IGraphicsEffect, wge::IGraphicsEffectSource, awge::IGraphicsEffectD2D1Interop>
{
public:
    // IGraphicsEffectD2D1Interop
    HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override;
    HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override;
    HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override;
    HRESULT STDMETHODCALLTYPE GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override;

    // IGraphicsEffect
    winrt::hstring Name();
    void Name(winrt::hstring name);

    std::vector<wge::IGraphicsEffectSource> Sources;
    D2D1_COMPOSITE_MODE Mode = D2D1_COMPOSITE_MODE_SOURCE_OVER;
private:
    winrt::hstring m_name = L"CompositeEffect";
};

////////////////////////////////////////////////////////////////////////////////
// CompositeEffect.cpp
HRESULT CompositeEffect::GetEffectId(GUID* id) noexcept
{
    if (id == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *id = CLSID_D2D1Composite;
    return S_OK;
}

HRESULT CompositeEffect::GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept
{
    if (index == nullptr || mapping == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    const std::wstring_view nameView(name);
    if (nameView == L"Mode")
    {
        *index = D2D1_COMPOSITE_PROP_MODE;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }

    return E_INVALIDARG;
}

HRESULT CompositeEffect::GetPropertyCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = 1;
    return S_OK;
}

HRESULT CompositeEffect::GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept try
{
    if (value == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    switch (index)
    {
        case D2D1_COMPOSITE_PROP_MODE:
            *value = wf::PropertyValue::CreateUInt32((UINT32)Mode).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        default:
            return E_BOUNDS;
    }

    return S_OK;
}
catch (...)
{
    return winrt::to_hresult();
}

HRESULT CompositeEffect::GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept try
{
    if (source == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    winrt::copy_to_abi(Sources.at(index), *reinterpret_cast<void**>(source));
    return S_OK;
}
catch (...)
{
    return winrt::to_hresult();
}

HRESULT CompositeEffect::GetSourceCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = static_cast<UINT>(Sources.size());
    return S_OK;
}

winrt::hstring CompositeEffect::Name()
{
    return m_name;
}

void CompositeEffect::Name(winrt::hstring name)
{
    m_name = name;
}

////////////////////////////////////////////////////////////////////////////////
// FloodEffect.h
struct FloodEffect : winrt::implements<FloodEffect, wge::IGraphicsEffect, wge::IGraphicsEffectSource, awge::IGraphicsEffectD2D1Interop>
{
public:
    // IGraphicsEffectD2D1Interop
    HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override;
    HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override;
    HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override;
    HRESULT STDMETHODCALLTYPE GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override;

    // IGraphicsEffect
    winrt::hstring Name();
    void Name(winrt::hstring name);

    winrt::Windows::UI::Color Color{};
private:
    winrt::hstring m_name = L"FloodEffect";
};

////////////////////////////////////////////////////////////////////////////////
// FloodEffect.cpp
HRESULT FloodEffect::GetEffectId(GUID* id) noexcept
{
    if (id == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *id = CLSID_D2D1Flood;
    return S_OK;
}

HRESULT FloodEffect::GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept
{
    if (index == nullptr || mapping == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    const std::wstring_view nameView(name);
    if (nameView == L"Color")
    {
        *index = D2D1_FLOOD_PROP_COLOR;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }

    return E_INVALIDARG;
}

HRESULT FloodEffect::GetPropertyCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = 1;
    return S_OK;
}

HRESULT FloodEffect::GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept try
{
    if (value == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    switch (index)
    {
        case D2D1_FLOOD_PROP_COLOR:
            *value = wf::PropertyValue::CreateSingleArray({
                Color.R / 255.0f,
                Color.G / 255.0f,
                Color.B / 255.0f,
                Color.A / 255.0f,
            }).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        default:
            return E_BOUNDS;
    }

    return S_OK;
}
catch (...)
{
    return winrt::to_hresult();
}

HRESULT FloodEffect::GetSource(UINT, awge::IGraphicsEffectSource** source) noexcept
{
    if (source == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    return E_BOUNDS;
}

HRESULT FloodEffect::GetSourceCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = 0;
    return S_OK;
}

winrt::hstring FloodEffect::Name()
{
    return m_name;
}

void FloodEffect::Name(winrt::hstring name)
{
    m_name = name;
}

////////////////////////////////////////////////////////////////////////////////
// GaussianBlurEffect.h
struct GaussianBlurEffect : winrt::implements<GaussianBlurEffect, wge::IGraphicsEffect, wge::IGraphicsEffectSource, awge::IGraphicsEffectD2D1Interop>
{
public:
    // IGraphicsEffectD2D1Interop
    HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override;
    HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override;
    HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override;
    HRESULT STDMETHODCALLTYPE GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override;

    // IGraphicsEffect
    winrt::hstring Name();
    void Name(winrt::hstring name);

    wge::IGraphicsEffectSource Source;

    float BlurAmount = 3.0f;
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION Optimization = MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED;
    D2D1_BORDER_MODE BorderMode = D2D1_BORDER_MODE_SOFT;
private:
    winrt::hstring m_name = L"GaussianBlurEffect";
};

////////////////////////////////////////////////////////////////////////////////
// GaussianBlurEffect.cpp
HRESULT GaussianBlurEffect::GetEffectId(GUID* id) noexcept
{
    if (id == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *id = CLSID_D2D1GaussianBlur;
    return S_OK;
}

HRESULT GaussianBlurEffect::GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept
{
    if (index == nullptr || mapping == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    const std::wstring_view nameView(name);
    if (nameView == L"BlurAmount")
    {
        *index = D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }
    else if (nameView == L"Optimization")
    {
        *index = D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }
    else if (nameView == L"BorderMode")
    {
        *index = D2D1_GAUSSIANBLUR_PROP_BORDER_MODE;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }

    return E_INVALIDARG;
}

HRESULT GaussianBlurEffect::GetPropertyCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = 3;
    return S_OK;
}

HRESULT GaussianBlurEffect::GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept try
{
    if (value == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    switch (index)
    {
        case D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION:
            *value = wf::PropertyValue::CreateSingle(BlurAmount).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        case D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION:
            *value = wf::PropertyValue::CreateUInt32((UINT32)Optimization).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        case D2D1_GAUSSIANBLUR_PROP_BORDER_MODE:
            *value = wf::PropertyValue::CreateUInt32((UINT32)BorderMode).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        default:
            return E_BOUNDS;
    }

    return S_OK;
}
catch (...)
{
    return winrt::to_hresult();
}

HRESULT GaussianBlurEffect::GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept
{
    if (source == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    if (index == 0)
    {
        winrt::copy_to_abi(Source, *reinterpret_cast<void**>(source));
        return S_OK;
    }
    else
    {
        return E_BOUNDS;
    }
}

HRESULT GaussianBlurEffect::GetSourceCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = 1;
    return S_OK;
}

winrt::hstring GaussianBlurEffect::Name()
{
    return m_name;
}

void GaussianBlurEffect::Name(winrt::hstring name)
{
    m_name = name;
}

// clang-format on
namespace {
using namespace winrt::Windows::UI::Xaml;
using namespace Controls;
using namespace Media;
using Obj = winrt::Windows::Foundation::IInspectable;
using Elem = FrameworkElement;
using DP = DependencyProperty;
using V = VisualTreeHelper;
using Color = winrt::Windows::UI::Color;

enum class Target { Home, Search, Explorer };
Target target=Target::Home;
std::atomic<HWND> host{};
std::atomic<bool> stopping{};
HANDLE stopEvent{}, finder{};
UINT refresh{}, detach{};
constexpr int bounded(int value, int floor, int limit) {
    return value <= 0 ? 0 : std::min(std::max(value, floor), std::max(1, limit));
}
static_assert(bounded(0, 400, 900) == 0 && bounded(-1, 420, 880) == 0);
static_assert(bounded(650, 400, 900) == 650 && bounded(9999, 400, 900) == 900);
static_assert(bounded(1, 400, 900) == 400 && bounded(420, 420, 380) == 380);

// 当前 Windows 11 开始菜单的固定网格参数。外框额外保留 24 个逻辑像素，
// 因此 6 列时仍与现有的约 666 像素默认外框一致。
constexpr int kDefaultColumns = 6;
constexpr int kSideGap = 65;
constexpr int kIconWidth = 32;
constexpr int kIconHeight = 32;
constexpr int kColumnPitch = 96;
constexpr int kOuterEdge = 24;
int configuredColumns() {
    int value = Wh_GetIntSetting(L"columns");
    return value > 0 ? std::clamp(value, 1, 12) : kDefaultColumns;
}
int widthFromColumns() {
    int columns = configuredColumns();
    int panel = kSideGap * 2 + kIconWidth + (columns - 1) * kColumnPitch;
    return panel + kOuterEdge;
}

// 布局以逻辑像素存储，两个方向一次发布，避免读取到新宽度配旧高度。
constexpr PCWSTR measureKey=L"HomeSizeV2";
void publishSize(double w, double h) {
    if (w < 200 || h < 200 || w > 16000 || h > 16000) return;
    int packed=(int(std::lround(w))<<16) | int(std::lround(h));
    static int last=0;
    if (packed != last && Wh_SetIntValue(measureKey,packed)) last=packed;
}

// 资源管理器只处理搜索浮窗定位。四种尺寸接口适配自 m417z 的
// Start Menu Size 1.2（GPL-3.0），不处理键盘、输入法或搜索内容。
namespace ExplorerUI {
int dimension(bool horizontal) {
    unsigned value=Wh_GetIntValue(measureKey,0);
    int measured=horizontal ? int(value>>16) : int(value&0xffff);
    if (measured>=200 && measured<=16000) return measured;
    return horizontal ? widthFromColumns()
                      : bounded(Wh_GetIntSetting(L"height"), 420,16000);
}
int GetEffectiveSearchWidth() { return dimension(true); }
int GetEffectiveSearchHeight() { return dimension(false); }
using GetSearchPaneWidthAndHeight_t = int*(WINAPI*)(void* pThis,
                                                    int out[2],
                                                    const void* monitorInfo,
                                                    bool flag);
GetSearchPaneWidthAndHeight_t GetSearchPaneWidthAndHeight_Original;
int* WINAPI GetSearchPaneWidthAndHeight_Hook(void* pThis,
                                             int out[2],
                                             const void* monitorInfo,
                                             bool flag) {
    int* ret =
        GetSearchPaneWidthAndHeight_Original(pThis, out, monitorInfo, flag);

    Wh_Log(L"GetSearchPaneWidthAndHeight: %dx%d", out[0], out[1]);

    if (!stopping) {
        int dpi = 0;
        if (monitorInfo) memcpy(&dpi, static_cast<const BYTE*>(monitorInfo)+0x38, sizeof(dpi));
        if (dpi < 96 || dpi > 960) dpi = GetDpiForSystem();

        int w = GetEffectiveSearchWidth();
        int h = GetEffectiveSearchHeight();
        if (w > 0) {
            out[0] = MulDiv(w, dpi, 96);
        }
        if (h > 0) {
            out[1] = MulDiv(h, dpi, 96);
        }
    }

    return ret;
}

using GetDefaultStartSearchAppPopupHeight_t = int(WINAPI*)(void* pThis,
                                                           int trayStuckPlace,
                                                           const RECT* rect,
                                                           int dpi);
GetDefaultStartSearchAppPopupHeight_t
    GetDefaultStartSearchAppPopupHeight_Original;
int WINAPI GetDefaultStartSearchAppPopupHeight_Hook(void* pThis,
                                                    int trayStuckPlace,
                                                    const RECT* rect,
                                                    int dpi) {
    int result = GetDefaultStartSearchAppPopupHeight_Original(
        pThis, trayStuckPlace, rect, dpi);

    Wh_Log(L"GetDefaultStartSearchAppPopupHeight: %d", result);

    int h = GetEffectiveSearchHeight();
    if (!stopping && h > 0) {
        result = h;
    }

    return result;
}

using GetDefaultStartSearchAppWidth_t = int(WINAPI*)(void* pThis,
                                                     const void* monitorInfo);
GetDefaultStartSearchAppWidth_t GetDefaultStartSearchAppWidth_Original;
int WINAPI GetDefaultStartSearchAppWidth_Hook(void* pThis,
                                              const void* monitorInfo) {
    int result = GetDefaultStartSearchAppWidth_Original(pThis, monitorInfo);

    Wh_Log(L"GetDefaultStartSearchAppWidth: %d", result);

    int w = GetEffectiveSearchWidth();
    if (!stopping && w > 0) {
        result = w;
    }

    return result;
}

using GetSearchSize_t = float*(WINAPI*)(float out[2],
                                        const RECT* rect,
                                        int dpi);
GetSearchSize_t GetSearchSize_Original;
float* WINAPI GetSearchSize_Hook(float out[2], const RECT* rect, int dpi) {
    float* ret = GetSearchSize_Original(out, rect, dpi);

    Wh_Log(L"GetSearchSize: %.0fx%.0f", out[0], out[1]);

    if (!stopping) {
        int w = GetEffectiveSearchWidth();
        int h = GetEffectiveSearchHeight();
        if (w > 0) {
            out[0] = static_cast<float>(w);
        }
        if (h > 0) {
            out[1] = static_cast<float>(h);
        }
    }

    return ret;
}

bool HookTwinuiPcshellSymbols() {
    HMODULE module = GetModuleHandleW(L"twinui.pcshell.dll");
    if (!module) {
        Wh_Log(L"Failed to load twinui.pcshell.dll");
        return false;
    }

    // twinui.pcshell.dll
    WindhawkUtils::SYMBOL_HOOK symbolHooks[] = {
        {
            {LR"(private: struct std::pair<int,int> __cdecl SearchBoxOnTaskbarSearchAppPositioner::GetSearchPaneWidthAndHeight(struct MonitorInfo const &,bool)const )"},
            &GetSearchPaneWidthAndHeight_Original,
            GetSearchPaneWidthAndHeight_Hook,
        },
        {
            {LR"(private: int __cdecl SearchBoxOnTaskbarSearchAppPositioner::GetDefaultStartSearchAppPopupHeight(enum EDGEUI_TRAYSTUCKPLACE,struct tagRECT,int))"},
            &GetDefaultStartSearchAppPopupHeight_Original,
            GetDefaultStartSearchAppPopupHeight_Hook,
        },
        {
            {LR"(private: int __cdecl SearchBoxOnTaskbarSearchAppPositioner::GetDefaultStartSearchAppWidth(struct MonitorInfo const &))"},
            &GetDefaultStartSearchAppWidth_Original,
            GetDefaultStartSearchAppWidth_Hook,
            true,
        },
        {
            {LR"(struct winrt::Windows::Foundation::Size __cdecl GetSearchSize(struct tagRECT const &,int))"},
            &GetSearchSize_Original,
            GetSearchSize_Hook,
            true,
        },
    };

    if (!WindhawkUtils::HookSymbols(module, symbolHooks, ARRAYSIZE(symbolHooks))) {
        Wh_Log(L"HookSymbols failed");
        return false;
    }

    return true;
}

} // namespace ExplorerUI

// 以下状态只在对应窗口的界面线程访问，避免跨线程操作 XAML。
struct Edit {
    winrt::weak_ref<Elem> target;
    DP key;
    Obj before;
    Data::BindingBase binding;
};
std::vector<Edit> edits;
Window current{nullptr};
winrt::event_token visibility{};
struct HiddenWatch {
    winrt::weak_ref<Elem> target;
    int64_t token{};
};
std::vector<HiddenWatch> hiddenWatches;
UINT_PTR timer{};
int phase{}, columns{kDefaultColumns}, height{}, topGap{-1}, autoTopOffset{10}, opacity{50};
bool busy{}, diagnostic{};
// 与 TintedGlass 一致，先对真实背景模糊，再叠加一层未预乘的中性色。
struct GlassBrush : XamlCompositionBrushBaseT<GlassBrush> {
    wuc::Compositor compositor;
    Color tint;
    float radius;
    int state = 0;

    GlassBrush(const UIElement& owner, Color c, float r)
        : compositor(Hosting::ElementCompositionPreview::GetElementVisual(owner).Compositor()),
          tint(c), radius(r) {}

    void OnConnected() noexcept {
        try {
            if (CompositionBrush()) return;
            auto blur = winrt::make_self<GaussianBlurEffect>();
            blur->Source = wuc::CompositionEffectSourceParameter(L"backdrop");
            blur->BlurAmount = radius;
            auto flood = winrt::make_self<FloodEffect>();
            flood->Color = tint;
            auto mix = winrt::make_self<CompositeEffect>();
            mix->Sources.push_back(*blur);
            mix->Sources.push_back(*flood);
            auto factory = compositor.CreateEffectFactory(*mix);
            auto effect = factory.CreateBrush();
            effect.SetSourceParameter(L"backdrop", compositor.CreateBackdropBrush());
            CompositionBrush(effect);
            state = 1;
        } catch (...) {
            state = winrt::to_hresult();
            Wh_Log(L"背景模糊不可用，保留半透明调色 %08X", state);
            try { CompositionBrush(compositor.CreateColorBrush(tint)); } catch (...) {}
        }
    }
    void OnDisconnected() noexcept {
        state = 0;
        try {
            auto brush = CompositionBrush();
            CompositionBrush(nullptr);
            if (brush) brush.Close();
        } catch (...) {}
    }
};

struct Surface {
    winrt::com_ptr<GlassBrush> implementation;
    Brush brush{nullptr};
    void init(const UIElement& root, Color color, float radius) {
        if (brush) return;
        try {
            implementation = winrt::make_self<GlassBrush>(root, color, radius);
            brush = implementation.as<Brush>();
        } catch (...) {
            implementation = nullptr;
            brush = SolidColorBrush(color);
        }
    }
    int status() const { return implementation ? implementation->state : -1; }
};
Surface glass, soft, search;

RevealBorderBrush highlight{nullptr};

void stopHiddenWatches() {
    for (auto& watch : hiddenWatches) {
        try {
            if (auto e = watch.target.get())
                e.UnregisterPropertyChangedCallback(UIElement::VisibilityProperty(), watch.token);
        } catch (...) { Wh_Log(L"解除固定区事件失败 %08X", winrt::to_hresult()); }
    }
    hiddenWatches.clear();
}

void enforceHidden(const winrt::weak_ref<Elem>& weak) noexcept {
    try {
        if (auto e = weak.get()) {
            e.Visibility(Visibility::Collapsed);
            e.IsHitTestVisible(false);
            if (auto control = e.try_as<Control>()) control.IsTabStop(false);
        }
    } catch (...) { Wh_Log(L"固定区控件重新出现时隐藏失败 %08X", winrt::to_hresult()); }
}

// 文件夹只监听自身模板和实际底板。卸载或重读设置前先解绑，避免恢复时写回。
struct FolderWatch {
    winrt::weak_ref<Elem> target;
    DP property{nullptr};
    int64_t token{};
    winrt::event_token loaded{};
};
std::vector<FolderWatch> folderWatches;
winrt::weak_ref<Elem> folderModal;
bool folderPending{}, stylingFolder{};

void stopFolderWatches() {
    for (auto& watch : folderWatches) {
        try {
            if (auto e = watch.target.get()) {
                if (watch.property) e.UnregisterPropertyChangedCallback(watch.property, watch.token);
                else e.Loaded(watch.loaded);
            }
        } catch (...) { Wh_Log(L"解除文件夹事件失败 %08X", winrt::to_hresult()); }
    }
    folderWatches.clear();
    folderModal = {};
    folderPending = false;
}
void queueFolder() noexcept {
    if (stopping || stylingFolder || folderPending) return;
    if (auto h = host.load()) folderPending = !!PostMessageW(h, refresh, 2, 0);
}
void watchFolder(const Elem& e, const DP& key = nullptr) {
    if (!e) return;
    for (auto& watch : folderWatches)
        if (watch.property == key && watch.target.get() == e) return;
    folderWatches.reserve(folderWatches.size()+1);
    FolderWatch watch{winrt::make_weak(e), key};
    if (key) {
        watch.token = e.RegisterPropertyChangedCallback(key,
            [](DependencyObject const&, DP const&) noexcept { queueFolder(); });
    } else {
        watch.loaded = e.Loaded([](auto const&, auto const&) noexcept { queueFolder(); });
    }
    folderWatches.push_back(std::move(watch));
}

void restore() {
    stopFolderWatches();
    stopHiddenWatches();
    for (auto it = edits.rbegin(); it != edits.rend(); ++it) {
        try {
            if (auto e = it->target.get()) {
                if (it->binding) e.SetBinding(it->key, it->binding);
                else if (it->before == DP::UnsetValue()) e.ClearValue(it->key);
                else e.SetValue(it->key, it->before);
            }
        } catch (...) { Wh_Log(L"恢复属性失败 %08X", winrt::to_hresult()); }
    }
    edits.clear();
    glass = {}; soft = {}; search = {};
    highlight = nullptr;
}

// 同一控件的每个属性只保存一次，避免重开时把改过的值误记为系统值。
void put(const Elem& e, const DP& key, const Obj& value) {
    auto found = std::find_if(edits.begin(), edits.end(), [&](auto& item) {
        return item.key == key && item.target.get() == e;
    });
    if (found == edits.end()) {
        Data::BindingBase binding{nullptr};
        if (auto expression = e.GetBindingExpression(key)) binding = expression.ParentBinding();
        edits.push_back({winrt::make_weak(e), key, e.ReadLocalValue(key), binding});
    }
    e.SetValue(key, value);
}
template<class T> void set(const Elem& e, const DP& key, T v) {
    if (winrt::unbox_value_or<T>(e.GetValue(key), T{}) != v)
        put(e, key, winrt::box_value(v));
}
void watchHidden(const Elem& e) {
    auto found = std::find_if(hiddenWatches.begin(), hiddenWatches.end(),
        [&](auto& watch) { return watch.target.get() == e; });
    if (found != hiddenWatches.end()) return;

    set(e, UIElement::VisibilityProperty(), Visibility::Collapsed);
    set(e, UIElement::IsHitTestVisibleProperty(), false);
    if (auto control = e.try_as<Control>())
        set(control, Control::IsTabStopProperty(), false);

    auto weak = winrt::make_weak(e);
    auto token = e.RegisterPropertyChangedCallback(
        UIElement::VisibilityProperty(),
        [weak](DependencyObject const&, DP const&) noexcept {
            enforceHidden(weak);
        });
    hiddenWatches.push_back({std::move(weak), token});
}
void background(const Border& b, const Brush& brush) {
    if (brush && b.Background() != brush) put(b, Border::BackgroundProperty(), brush);
}
Elem child(const Elem& e, PCWSTR name) {
    if (e) for (int i=0, n=V::GetChildrenCount(e); i<n; ++i) {
        auto c = V::GetChild(e, i).try_as<Elem>();
        if (c && c.Name() == name) return c;
    }
    return nullptr;
}
// 仅检查图标列表的容器路径，保留编辑框、应用磁贴和点击空白处关闭的遮罩。
void clearFolderFill(const Elem& e) {
    DP key{nullptr};
    if (e.try_as<Border>()) key = Border::BackgroundProperty();
    else if (e.try_as<Panel>()) key = Panel::BackgroundProperty();
    else if (e.try_as<Control>()) key = Control::BackgroundProperty();
    else if (e.try_as<ContentPresenter>()) key = ContentPresenter::BackgroundProperty();
    if (!key) return;
    auto fill = e.GetValue(key).try_as<Brush>();
    if (fill) {
        auto solid = fill.try_as<SolidColorBrush>();
        if ((solid && solid.Color().A == 255) || fill.try_as<AcrylicBrush>())
            put(e, key, SolidColorBrush(Color{0,0,0,0}));
    }
    watchFolder(e, key);
}

// ContentControl 的内容可能由数据模板生成，只沿实际通往列表的路径处理背景。
bool styleFolderList(const Elem& e, int depth = 0) {
    if (!e || depth > 12) return false;
    bool list = e.Name() == L"FolderList";
    bool expanded = winrt::get_class_name(e) == L"StartMenu.ExpandedFolderList";
    if (!list && !expanded && (e.try_as<ItemsControl>() ||
        e.try_as<Primitives::ButtonBase>() || e.try_as<TextBox>())) return false;
    bool matched = list || expanded;
    if (!list && !e.try_as<ItemsControl>()) {
        for (int i=0, n=V::GetChildrenCount(e); i<n; ++i) {
            if (styleFolderList(V::GetChild(e, i).try_as<Elem>(), depth+1)) {
                matched = true;
                break;
            }
        }
    }
    if (matched) {
        clearFolderFill(e);
        if (expanded) watchFolder(e);
    }
    return matched;
}

void styleFolder() noexcept {
    if (stylingFolder) return;
    stylingFolder = true;
    struct Reset { ~Reset() { stylingFolder = false; } } reset;
    try {
        auto modal = folderModal.get();
        if (!modal || !glass.brush || stopping) return;
        std::erase_if(folderWatches, [](auto& w) { return !w.target.get(); });
        auto root = child(modal, L"Root");
        if (!root) return;
        watchFolder(root, UIElement::VisibilityProperty());
        auto content = child(root, L"ContentControl").try_as<ContentControl>();
        if (!content || !child(root, L"LightDismissLayer")) return;
        // 关闭时底板只有 2×2。按模板层级定位，不依赖可见性、尺寸或动画完成时间。
        Border plate{nullptr};
        for (int i=0, n=V::GetChildrenCount(root); i<n; ++i) {
            auto b = V::GetChild(root, i).try_as<Border>();
            if (!b || !b.Name().empty()) continue;
            if (plate) return; // 模板不明确时不改动其它背景。
            plate = b;
        }
        if (!plate) return;
        set(plate, Border::CornerRadiusProperty(), CornerRadius{14,14,14,14});
        set(plate, Border::BorderThicknessProperty(), Thickness{});
        background(plate, glass.brush);
        watchFolder(plate, Border::BackgroundProperty());
        watchFolder(content, ContentControl::ContentProperty());
        watchFolder(content);
        if (auto value = content.Content().try_as<Elem>()) watchFolder(value);
        // 内容尚未装入时也保护外层，后续由加载或内容变更事件补齐列表路径。
        if (!styleFolderList(content)) clearFolderFill(content);
        if (diagnostic) {
            wchar_t msg[192];
            swprintf_s(msg, L"plate=%.0fx%.0f glass=%d visible=%d watches=%zu opacity=%d",
                       plate.ActualWidth(), plate.ActualHeight(), int(plate.Background()==glass.brush),
                       int(modal.Visibility()==Visibility::Visible), folderWatches.size(), opacity);
            Wh_SetStringValue(L"FolderCheck", msg);
        }
    } catch (...) { Wh_Log(L"更新文件夹材质失败 %08X", winrt::to_hresult()); }
}

void bindFolder(const Elem& modal) {
    if (folderModal.get() != modal) {
        stopFolderWatches();
        folderModal = winrt::make_weak(modal);
        watchFolder(modal);
        watchFolder(modal, UIElement::VisibilityProperty());
    }
    styleFolder();
}

void constrain(const Elem& e, bool horizontal, double v) {
    auto lo = horizontal ? Elem::MinWidthProperty() : Elem::MinHeightProperty();
    auto hi = horizontal ? Elem::MaxWidthProperty() : Elem::MaxHeightProperty();
    auto size = horizontal ? Elem::WidthProperty() : Elem::HeightProperty();
    if (winrt::unbox_value<double>(e.GetValue(hi)) < v) set(e, hi, v);
    set(e, lo, v);
    set(e, hi, v);
    set(e, size, v);
}
struct Layout {
    Elem frame{nullptr}, animation{nullptr}, menu{nullptr};
    Elem classic{nullptr}, launcher{nullptr};
    int surfaces{}, highlights{}, errors{}, visited{}, hidden{};
    double panelW{}, panelH{};
    Elem panel{nullptr}, start{nullptr};
    GridView pinned{nullptr};
    std::vector<Elem> logos, tiles;
};


// 只使用实际排版的元素。文件夹和应用的图标框可能不同，统一取居中的图标区域。
void alignFirstRow(const Layout& l) {
    if (!l.panel || !l.start || !l.pinned || l.panelW<200 || l.panelH<200) return;
    auto margin=l.start.Margin();
    const double w=l.panelW;
    // 该布局为每列 96，文件夹图标宽 38，未完成首次排版时按默认布局预估。
    int cols=std::max(1,int((w-64.)/96.));
    double left=(w-(cols-1)*96.-38.)*.5, right=left;
    double top=84.+margin.Top;
    int count=0, kind=0;
    double slotW=0, slotH=0;
    try {
        auto panelOrigin=l.panel.TransformToVisual(nullptr).TransformPoint({0,0});
        for (int k=0;k<2 && !count;++k) {
            double firstY=1e6;
            for (const auto& cell : (k==0 ? l.logos : l.tiles)) {
                double cw=cell.ActualWidth(), ch=cell.ActualHeight();
                if (cw<20 || cw>115 || ch<20 || ch>105) continue;
                auto pos=cell.TransformToVisual(nullptr).TransformPoint({0,0});
                double edge=k==0 ? std::min({cw,ch,38.}) : 38.;
                double x=pos.X-panelOrigin.X+(cw-edge)*.5;
                double y=pos.Y-panelOrigin.Y+(k==0 ? (ch-edge)*.5 : 10.);
                if (!std::isfinite(x) || !std::isfinite(y) || x<0 || x+edge>w ||
                    y< -30 || y>firstY+6 || y>l.panelH-65) continue;
                if (y<firstY-6) {
                    count=0;
                    firstY=y;
                    left=right=w;
                    slotW=cw; slotH=ch;
                }
                left=std::min(x,left);
                right=std::min(w-x-edge,right);
                firstY=std::min(firstY,y);
                ++count;
            }
            if (count) { top=firstY; kind=k+1; }
        }
    } catch (...) { Wh_Log(L"图标尚未完成布局 %08X",winrt::to_hresult()); }
    // 滚动时不追随离开顶部的首行，避免把滚动量误当作空白。
    if (std::abs(top-margin.Top-84.)>24.) top=84.+margin.Top;
    // 自动模式使用固定网格的左右留白，而不是使用当前首行的 Y 位置或
    // 不完整首行元素推导间距。固定高度较大时，系统会把图标区垂直居中，
    // 旧逻辑会把这段居中空白误认为顶部留白。
    double gap=kSideGap;
    double desired=std::clamp(topGap<0 ? std::round(gap-autoTopOffset) : double(topGap),
                              0.,std::max(0.,l.panelH-180.));
    if (diagnostic) {
        wchar_t msg[240];
        swprintf_s(msg,L"pass=%d mode=%d offset=%d cells=%d kind=%d sizes=%zu/%zu slot=%.1fx%.1f left=%.1f right=%.1f top=%.1f target=%.1f margin=%.1f",
                   phase,topGap,autoTopOffset,count,kind,l.logos.size(),l.tiles.size(),slotW,slotH,left,right,top,desired,margin.Top);
        Wh_SetStringValue(L"GapCheck",msg);
    }
    double delta=std::round(desired-top);
    if (std::abs(delta)<.6) return;
    margin.Top=std::clamp(margin.Top+delta,-160.,l.panelH-145.);
    set(l.start,Elem::MarginProperty(),margin);
}


void decorate(const Elem& e, const Elem& parent, Layout& l) {
    auto name = e.Name();
    if (target == Target::Home) {
        if (name == L"LogoContainer") l.logos.push_back(e);
        if (name == L"DroppedFlickerWorkaroundWrapper") l.tiles.push_back(e);
        if (name == L"StartFrame") l.start=e;
        if (name == L"PinnedList" && !l.pinned) l.pinned=e.try_as<GridView>();
        if (name == L"PinnedListHeaderGrid" || name == L"ShowMorePinnedGrid") {
            // 只绑定一次可见性事件，不轮询布局。系统在拖动图标后重新显示
            // 该控件时，回调会立即折叠它，并禁止鼠标和键盘交互。
            watchHidden(e);
            l.hidden |= name == L"PinnedListHeaderGrid" ? 1 : 2;
            return;
        }
        if (name == L"SearchBoxToggleButton" || name == L"StartMenuSearchBox") {
            // 保留原来的焦点与键盘处理，只收起外观和占位。
            set(e, Elem::MarginProperty(), Thickness{});
            constrain(e, false, 0.);
            set(e, UIElement::OpacityProperty(), 0.);
            l.hidden |= 4;
            return;
        }
    }
    if (target == Target::Home && (name == L"TopLevelSuggestionsRoot" || (l.classic &&
        (name == L"ShowMoreSuggestions" || name == L"SuggestionsParentContainer" ||
         name == L"TopLevelSuggestionsListHeader")))) {
        set(e, UIElement::VisibilityProperty(), Visibility::Collapsed);
    }
    auto b = e.try_as<Border>();
    if (!b) return;
    if (name == L"AcrylicOverlay" || name == L"LayerBorder" || name == L"AccentLayerBorder") {
        set(e, UIElement::VisibilityProperty(), Visibility::Collapsed);
        return;
    }
    bool main = name == L"AcrylicBorder" || name == L"AppBorder" || name == L"AccentAppBorder";
    if (main && b.ActualWidth()>l.panelW && b.Visibility()==Visibility::Visible) {
        l.panel=b; l.panelW=b.ActualWidth(); l.panelH=b.ActualHeight();
    }
    bool shadow = name == L"dropshadow" || name == L"StartDropShadow";
    bool field = name == L"TaskbarSearchBackground" || name == L"BorderElement";
    if (main || shadow || field) {
        set(b, Border::CornerRadiusProperty(), CornerRadius{14,14,14,14});
        if (!shadow) {
            background(b, main ? glass.brush : (name == L"TaskbarSearchBackground" ? search.brush : soft.brush));
            if (!field) set(b, Border::BorderThicknessProperty(), Thickness{});
            ++l.surfaces;
        }
    }
    if (target == Target::Search || !highlight || !parent) return;
    bool tile = parent.Name() == L"DroppedFlickerWorkaroundWrapper";
    if (!tile && !field && name.empty() && parent.try_as<Grid>()) {
        auto p = V::GetParent(parent);
        if (p) tile = !!p.try_as<Primitives::ButtonBase>();
    }
    if (tile || field) {
        if (b.BorderBrush() != highlight) put(b, Border::BorderBrushProperty(), highlight);
        set(b, Border::BorderThicknessProperty(), Thickness{1,1,1,1});
        ++l.highlights;
    }
}
void walk(const Elem& e, const Elem& parent, Layout& l, int depth) {
    if (!e || depth > 70 || ++l.visited > 14000) return;
    auto type = winrt::get_class_name(e);
    if (target == Target::Home && type == L"StartMenu.FolderModal" && e.Name() == L"StartFolderModal") {
        try { bindFolder(e); } catch (...) { ++l.errors; }
    }
    if (depth <= 12) {
        if (type == L"StartDocked.StartSizingFrame") l.classic = e;
        if (type == L"StartDocked.LauncherFrame") l.launcher = e;
        if (!l.frame && e.Name() == L"FrameRoot") {
            auto a = child(e, L"AnimationRoot");
            if (auto m = child(a, L"MainMenu")) {
                l.frame = e; l.animation = a; l.menu = m;
            }
        }
    }
    try { decorate(e, parent, l); } catch (...) { ++l.errors; }
    for (int i=0, n=V::GetChildrenCount(e); i<n && l.visited<14000; ++i)
        walk(V::GetChild(e, i).try_as<Elem>(), e, l, depth+1);
}

void apply(HWND h) {
    if (!current) {
        current = Window::Current();
        if (!current) return;
        visibility = current.VisibilityChanged([h](auto const&, auto const& args) noexcept {
            if (args.Visible() && !stopping) PostMessageW(h, refresh, 0, 0);
        });
    }
    auto view = current.Content();
    if (!view) return;
    auto root = view.try_as<Elem>();
    if (!root) return;
    std::erase_if(edits, [](auto& edit) { return !edit.target.get(); });
    Layout l;
    try {
        uint8_t alpha = static_cast<uint8_t>(std::lround(std::clamp(opacity, 0, 100) * 255.0 / 100.0));
        uint8_t searchAlpha = static_cast<uint8_t>(std::lround(alpha * (0x15 /  double(0x80))));
        glass.init(root, {alpha, 0, 0, 0}, 18.f);
        soft.init(root, {0x1A, 255, 255, 255}, 18.f);
        search.init(root, {searchAlpha, 0, 0, 0}, 25.f);
        if (!highlight) {
            RevealBorderBrush brush;
            brush.Color({0,0,0,0});
            brush.TargetTheme(ApplicationTheme::Dark);
            highlight = brush;
        }
    } catch (...) { Wh_Log(L"材质不可用 %08X", winrt::to_hresult()); }
    walk(root, nullptr, l, 0);
    MONITORINFO info{sizeof(info)};
    int maxW=3840, maxH=2160;
    if (GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &info)) {
        auto r = info.rcWork;
        UINT dpi = GetDpiForWindow(h);
        if (!dpi) dpi = 96;
        maxW = MulDiv(r.right-r.left, 96, dpi) - 24;
        maxH = MulDiv(r.bottom-r.top, 96, dpi) - 24;
    }
    int w = std::min(widthFromColumns(), std::max(1, maxW));
    int y = bounded(height, 420, maxH);
    double actualW=0, actualH=0;
    if (target == Target::Search) {
        actualW=root.ActualWidth();
        actualH=root.ActualHeight();
    } else if (l.menu) {
        double edge = l.frame.ActualWidth() - l.animation.ActualWidth();
        if (edge < 0 || edge > 96 || l.animation.ActualWidth() == 0) edge=0;
        if (w) constrain(l.menu, true, std::max(1., w-edge));
        if (y) {
            set(l.frame, Elem::MarginProperty(), Thickness{});
            constrain(l.frame, false, y);
        }
        actualW = l.menu.ActualWidth()+edge;
        actualH = l.frame.ActualHeight();
    } else if (l.classic) {
        if (w) {
            auto panel = child(l.launcher, L"RootPanel");
            auto grid = child(panel ? panel : l.launcher, L"RootGrid");
            if (auto body = child(grid, L"RootContent")) set(body, Elem::MinWidthProperty(), 0.);
            if (panel && grid) constrain(grid, true, std::max(w-24,1));
            constrain(l.classic, true, std::max(w-24,1));
        }
        if (y) constrain(l.classic, false, std::max(y-24,1));
        actualW=l.classic.ActualWidth()+24; actualH=l.classic.ActualHeight()+24;
    }
    if (target == Target::Home && (l.menu || l.classic)) {
        // 动画首帧可能还没测量，显式指定的方向先采用设置值。
        publishSize(w ? w : actualW, y ? y : actualH);
        if (l.menu) {
            if (diagnostic && !phase) {
                Wh_SetIntValue(L"GapNodes",(l.panel?1:0)|(l.start?2:0)|(l.pinned?4:0));
            }
            try { alignFirstRow(l); }
            catch (...) { auto hr=winrt::to_hresult(); if (diagnostic) Wh_SetIntValue(L"LastError",hr); }
        }
    }
    if (diagnostic || phase == 3) {
        wchar_t msg[320];
        swprintf_s(msg, L"pid=%lu tick=%llu visible=%d pass=%d layout=%s requested=%dx%d effective=%dx%d actual=%.1fx%.1f surfaces=%d highlights=%d errors=%d nodes=%d main=%d field=%d search=%d hidden=%d panel=%.0fx%.0f",
                   GetCurrentProcessId(), GetTickCount64(), int(current.Visible()), phase,
                   target == Target::Search ? L"search" : l.menu ? L"modern" : l.classic ? L"classic" : L"unknown",
                   columns,height,w,y,actualW,actualH,l.surfaces,l.highlights,l.errors,l.visited,glass.status(),soft.status(),search.status(),l.hidden,l.panelW,l.panelH);
        Wh_Log(L"%s", msg);
        if (diagnostic) Wh_SetStringValue(target == Target::Home ? L"LayoutCheck" : L"SearchCheck", msg);
    }
}

// 打开时分四次检查，覆盖异步加载及动画结束后的重新测量，空闲时不轮询。
void schedule(HWND h) {
    if (timer) KillTimer(h, timer);
    phase = 0;
    timer = SetTimer(h, reinterpret_cast<UINT_PTR>(&timer), 10, nullptr);
}
void clear(HWND h) {
    if (timer) KillTimer(h, timer);
    timer=0;
    if (current && visibility) current.VisibilityChanged(visibility);
    visibility={};
    restore();
    current=nullptr;
}
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp, DWORD_PTR) {
    if (msg == detach || msg == WM_NCDESTROY) {
        clear(h);
        host=nullptr;
        WindhawkUtils::RemoveWindowSubclassFromAnyThread(h, proc);
        if (msg == detach) return 0;
    } else if (!stopping) {
        if (msg == WM_TIMER && timer && wp == timer) {
            KillTimer(h, timer);
            timer=0;
            busy=true;
            try { apply(h); }
            catch (...) {
                auto hr=winrt::to_hresult();
                Wh_Log(L"应用样式失败 %08X", hr);
                if (diagnostic) Wh_SetIntValue(L"LastError", hr);
            }
            busy=false;
            constexpr int delays[]{65, 190, 440};
            if (phase < 3 && !stopping) {
                timer=SetTimer(h, reinterpret_cast<UINT_PTR>(&timer), delays[phase++], nullptr);
            }
            return 0;
        }
        if (msg == refresh) {
            if (wp == 2) {
                if (folderPending) { folderPending = false; styleFolder(); }
                return 0;
            }
            if (wp == 1) {
                restore();
                columns=configuredColumns();
                height=Wh_GetIntSetting(L"height");
                topGap=Wh_GetIntSetting(L"topGap");
                autoTopOffset=Wh_GetIntSetting(L"autoTopOffset");
                opacity=std::clamp(Wh_GetIntSetting(L"opacity"), 0, 100);
                diagnostic=Wh_GetIntSetting(L"diagnostic") != 0;
            }
            schedule(h);
            return 0;
        }
        if (!busy && ((msg == WM_SHOWWINDOW && wp) || msg == WM_SETFOCUS ||
                      msg == WM_DPICHANGED || msg == WM_DISPLAYCHANGE ||
                      (msg == WM_ACTIVATE && LOWORD(wp) != WA_INACTIVE)))
            schedule(h);
    }
    return DefSubclassProc(h,msg,wp,lp);
}
DWORD WINAPI locate(void*) {
    while (!stopping) {
        HWND found{};
        EnumWindows([](HWND h, LPARAM data)->BOOL {
            DWORD pid{};
            wchar_t cls[64]{};
            GetWindowThreadProcessId(h,&pid);
            if (pid == GetCurrentProcessId() && GetClassNameW(h,cls,64) &&
                !wcscmp(cls,L"Windows.UI.Core.CoreWindow")) {
                *reinterpret_cast<HWND*>(data)=h;
                return FALSE;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&found));
        if (found && WindhawkUtils::SetWindowSubclassFromAnyThread(found, proc, 0)) {
            host=found;
            PostMessageW(found,refresh,1,0);
            return 0;
        }
        if (WaitForSingleObject(stopEvent,250) != WAIT_TIMEOUT) break;
    }
    return 0;
}
} // namespace

BOOL Wh_ModInit() {
    wchar_t path[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr,path,MAX_PATH)) return FALSE;
    auto file=wcsrchr(path,L'\\');
    if (!file) return FALSE;
    ++file;
    if (!_wcsicmp(file,L"explorer.exe")) {
        target=Target::Explorer;
        bool ok=ExplorerUI::HookTwinuiPcshellSymbols();
        if (Wh_GetIntSetting(L"diagnostic")) Wh_SetIntValue(L"SizeHook",ok);
        return ok;
    }
    if (!_wcsicmp(file,L"SearchHost.exe")) target=Target::Search;
    else if (_wcsicmp(file,L"StartMenuExperienceHost.exe")) return FALSE;
    refresh=RegisterWindowMessageW(WH_MOD_ID L".Refresh");
    detach=RegisterWindowMessageW(WH_MOD_ID L".Detach");
    if (!refresh || !detach) return FALSE;
    stopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    return stopEvent != nullptr;
}
void Wh_ModAfterInit() {
    if (target==Target::Explorer) return;
    finder=CreateThread(nullptr,0,locate,nullptr,0,nullptr);
}
void Wh_ModSettingsChanged() {
    if (HWND h=host.load()) PostMessageW(h, refresh, 1, 0);
}
void Wh_ModBeforeUninit() {
    stopping=true;
    if (target==Target::Explorer) return;
    SetEvent(stopEvent);
    if (finder) {
        WaitForSingleObject(finder,INFINITE);
        CloseHandle(finder);
    }
    if (HWND h=host.load()) SendMessageW(h, detach, 0, 0);
    CloseHandle(stopEvent);
}
void Wh_ModUninit() {}


