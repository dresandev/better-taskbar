// Se ejecuta dentro de explorer.exe: localiza el fondo de la barra y cambia su brocha.
#include "pch.h"
#include "effects.h"

namespace wux = winrt::Windows::UI::Xaml;
namespace wuc = winrt::Windows::UI::Composition;
using Shape = wux::Shapes::Rectangle; // "Rectangle" ya existe en Win32
using wux::Media::Brush;

extern "C" IMAGE_DOS_HEADER __ImageBase;
static const HMODULE g_module = reinterpret_cast<HMODULE>(&__ImageBase);

// {6B0E3E52-8C0B-4F0E-9D0C-5C2B7D3A91E4}
static constexpr CLSID CLSID_Tap{ 0x6b0e3e52, 0x8c0b, 0x4f0e, { 0x9d, 0x0c, 0x5c, 0x2b, 0x7d, 0x3a, 0x91, 0xe4 } };

// ---------------------------------------------------------------- configuracion

struct Config
{
    bool enabled = true;
    bool border = false;
    float blur = 20;
    winrt::Windows::UI::Color color{};
    bool operator==(Config const&) const = default;
};

static wchar_t g_dir[MAX_PATH]; // carpeta de la DLL, terminada en '\'

static constexpr wchar_t ThemeKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";

// Tema del sistema, que es el que sigue la barra (no el de las aplicaciones).
static bool IsLightTheme()
{
    DWORD light = 0, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, ThemeKey, L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light != 0;
}

static Config ReadConfig()
{
    wchar_t path[MAX_PATH + 16];
    wcscpy_s(path, g_dir);
    wcscat_s(path, L"config.ini");

    auto number = [&](const wchar_t* key, int fallback, int max) {
        int value = static_cast<int>(GetPrivateProfileIntW(L"taskbar", key, fallback, path));
        return value < 0 ? 0 : value > max ? max : value;
    };

    // color_light o color_dark segun el tema; si falta, se usa "color" para ambos.
    wchar_t common[32], text[32];
    GetPrivateProfileStringW(L"taskbar", L"color", L"#1E1E2E", common, ARRAYSIZE(common), path);
    GetPrivateProfileStringW(L"taskbar", IsLightTheme() ? L"color_light" : L"color_dark", common, text, ARRAYSIZE(text), path);
    const unsigned long rgb = wcstoul(text[0] == L'#' ? text + 1 : text, nullptr, 16);

    Config c;
    c.enabled = number(L"enabled", 1, 1) != 0;
    c.border = number(L"border", 0, 1) != 0;
    c.blur = static_cast<float>(number(L"blur", 20, 100));
    c.color = { static_cast<uint8_t>(number(L"opacity", 60, 100) * 255 / 100),
        static_cast<uint8_t>(rgb >> 16), static_cast<uint8_t>(rgb >> 8), static_cast<uint8_t>(rgb) };
    return c;
}

// ---------------------------------------------------------------- brocha con blur

struct BlurBrush : wux::Media::XamlCompositionBrushBaseT<BlurBrush>
{
    BlurBrush(wuc::Compositor compositor, Config const& c) : m_compositor(std::move(compositor)), m_config(c) {}

    void OnConnected()
    {
        if (CompositionBrush()) return;
        auto blur = winrt::make_self<fx::Blur>();
        blur->source = wuc::CompositionEffectSourceParameter(L"backdrop");
        blur->amount = m_config.blur;
        auto over = winrt::make_self<fx::Over>();
        over->bottom = *blur;
        over->top = wuc::CompositionEffectSourceParameter(L"tint");

        auto brush = m_compositor.CreateEffectFactory(*over).CreateBrush();
        brush.SetSourceParameter(L"backdrop", m_compositor.CreateBackdropBrush());
        brush.SetSourceParameter(L"tint", m_compositor.CreateColorBrush(m_config.color));
        CompositionBrush(brush);
    }

    void OnDisconnected()
    {
        if (auto brush = CompositionBrush())
        {
            CompositionBrush(nullptr);
            brush.Close();
        }
    }

private:
    wuc::Compositor m_compositor;
    Config m_config;
};

// ---------------------------------------------------------------- barras encontradas

struct Part
{
    InstanceHandle handle;
    bool isBorder;
    winrt::weak_ref<Shape> shape;
    Brush original{ nullptr }; // la ultima que puso Explorer
    Brush applied{ nullptr };  // la ultima que pusimos nosotros
    int64_t token = 0;
};

// Se reservan una vez y no se liberan: evita destructores al cerrarse Explorer.
static std::mutex& g_lock = *new std::mutex;
static std::vector<std::shared_ptr<Part>>& g_parts = *new std::vector<std::shared_ptr<Part>>;
static Config g_config;

// Debe llamarse en el hilo de UI de la barra.
static void Apply(Part& part, Config const& c)
{
    auto shape = part.shape.get();
    if (!shape) return;

    if (!c.enabled || (part.isBorder && c.border))
        part.applied = part.original;
    else if (part.isBorder)
        part.applied = wux::Media::SolidColorBrush(winrt::Windows::UI::Color{});
    else if (c.blur > 0 && c.color.A < 255)
        part.applied = winrt::make<BlurBrush>(wux::Hosting::ElementCompositionPreview::GetElementVisual(shape).Compositor(), c);
    else
        part.applied = wux::Media::SolidColorBrush(c.color); // sin blur: lo mas barato
    shape.Fill(part.applied);
}

// Explorer repone su fondo al terminar de arrancar o al cambiar de tema: lo guardamos y volvemos a aplicar.
static void OnFillChanged(Part& part)
{
    auto shape = part.shape.get();
    if (!shape || shape.Fill() == part.applied) return;

    part.original = shape.Fill();
    Config config;
    {
        std::scoped_lock lock(g_lock);
        config = g_config;
    }
    Apply(part, config);
}

static void ApplyAll()
{
    std::vector<std::shared_ptr<Part>> parts;
    Config config;
    {
        std::scoped_lock lock(g_lock);
        parts = g_parts;
        config = g_config;
    }
    for (auto const& part : parts)
    {
        try
        {
            if (auto shape = part->shape.get())
                shape.Dispatcher().RunAsync(winrt::Windows::UI::Core::CoreDispatcherPriority::Normal, [part, config] {
                    try { Apply(*part, config); } catch (...) {}
                });
        }
        catch (...) {}
    }
}

// Duerme hasta que cambia la carpeta de config.ini o el tema de Windows, y recarga.
static void WatchConfig()
{
    HANDLE folder = FindFirstChangeNotificationW(g_dir, FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME);
    if (folder == INVALID_HANDLE_VALUE) return;

    HKEY key = nullptr;
    HANDLE theme = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    RegOpenKeyExW(HKEY_CURRENT_USER, ThemeKey, 0, KEY_NOTIFY, &key);
    auto watchTheme = [&] { return theme && key && RegNotifyChangeKeyValue(key, FALSE, REG_NOTIFY_CHANGE_LAST_SET, theme, TRUE) == ERROR_SUCCESS; };

    const HANDLE events[]{ folder, theme };
    DWORD count = watchTheme() ? 2 : 1; // si falla el aviso del tema, seguimos con el archivo

    for (;;)
    {
        // Se lee despues de activar los avisos para no perder ningun cambio.
        const Config next = ReadConfig();
        bool changed;
        {
            std::scoped_lock lock(g_lock);
            changed = !(next == g_config);
            g_config = next;
        }
        if (changed) ApplyAll();

        const DWORD event = WaitForMultipleObjects(count, events, FALSE, INFINITE);
        if (event == WAIT_OBJECT_0)
        {
            Sleep(100); // el editor puede guardar en varios pasos
            if (!FindNextChangeNotification(folder)) return;
        }
        else if (event == WAIT_OBJECT_0 + 1) count = watchTheme() ? 2 : 1;
        else return;
    }
}

// ---------------------------------------------------------------- observador del arbol XAML

struct Watcher : winrt::implements<Watcher, IVisualTreeServiceCallback2, winrt::non_agile>
{
    explicit Watcher(winrt::com_ptr<IXamlDiagnostics> diagnostics) : m_diagnostics(std::move(diagnostics)) {}

    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation relation, VisualElement element, VisualMutationType type) noexcept override
    {
        try
        {
            if (type == Add) OnAdd(relation.Parent, element);
            else OnRemove(element.Handle);
        }
        catch (...) {}

        // Estas cadenas pasan a ser nuestras: sin esto Explorer perderia memoria.
        SysFreeString(element.SrcInfo.FileName);
        SysFreeString(element.SrcInfo.Hash);
        SysFreeString(element.Name);
        SysFreeString(element.Type);
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle, VisualElementState, LPCWSTR) noexcept override { return S_OK; }

private:
    void OnAdd(InstanceHandle parent, VisualElement const& element)
    {
        const std::wstring_view name = element.Name ? element.Name : L"";
        const bool isBorder = name == L"BackgroundStroke";
        if (!isBorder && name != L"BackgroundFill") return;

        auto shape = FromHandle(element.Handle).try_as<Shape>();
        if (!shape || !IsTaskbarBackground(FromHandle(parent).try_as<wux::DependencyObject>())) return;

        auto part = std::make_shared<Part>(element.Handle, isBorder, shape, shape.Fill());
        part->token = shape.RegisterPropertyChangedCallback(wux::Shapes::Shape::FillProperty(), [part](auto&&, auto&&) {
            try { OnFillChanged(*part); } catch (...) {}
        });
        Config config;
        {
            std::scoped_lock lock(g_lock);
            g_parts.push_back(part);
            config = g_config;
        }
        Apply(*part, config);
    }

    void OnRemove(InstanceHandle handle)
    {
        std::shared_ptr<Part> part;
        {
            std::scoped_lock lock(g_lock);
            auto it = std::find_if(g_parts.begin(), g_parts.end(), [&](auto const& p) { return p->handle == handle; });
            if (it == g_parts.end()) return;
            part = *it;
            g_parts.erase(it);
        }
        // Dejarlo como estaba, por si Explorer reutiliza el elemento.
        if (auto shape = part->shape.get())
        {
            shape.UnregisterPropertyChangedCallback(wux::Shapes::Shape::FillProperty(), part->token);
            shape.Fill(part->original);
        }
    }

    static bool IsTaskbarBackground(wux::DependencyObject node)
    {
        for (; node; node = wux::Media::VisualTreeHelper::GetParent(node))
        {
            if (auto fe = node.try_as<wux::FrameworkElement>(); fe && fe.Name() == L"HoverFlyoutBackgroundControl") return false;
            if (winrt::get_class_name(node) == L"Taskbar.TaskbarFrame") return true;
        }
        return false;
    }

    winrt::Windows::Foundation::IInspectable FromHandle(InstanceHandle handle)
    {
        winrt::Windows::Foundation::IInspectable object;
        winrt::check_hresult(m_diagnostics->GetIInspectableFromHandle(handle, reinterpret_cast<::IInspectable**>(winrt::put_abi(object))));
        return object;
    }

    winrt::com_ptr<IXamlDiagnostics> m_diagnostics;
};

// ---------------------------------------------------------------- arranque

// XAML crea este objeto y nos entrega el acceso a su arbol visual.
struct Tap : winrt::implements<Tap, IObjectWithSite, winrt::non_agile>
{
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown* site) noexcept override try
    {
        m_site.copy_from(site);
        if (!site) return S_OK;

        auto diagnostics = m_site.as<IXamlDiagnostics>();
        auto service = m_site.as<IVisualTreeService3>();
        auto watcher = winrt::make_self<Watcher>(diagnostics);
        // Desde otro hilo: hacerlo en el de UI puede bloquear Explorer.
        std::thread([service, watcher] { service->AdviseVisualTreeChange(watcher.get()); }).detach();
        return S_OK;
    }
    catch (...) { return winrt::to_hresult(); }

    HRESULT STDMETHODCALLTYPE GetSite(REFIID iid, void** out) noexcept override
    {
        *out = nullptr;
        return m_site ? HRESULT(m_site.as(iid, out)) : E_FAIL;
    }

private:
    winrt::com_ptr<IUnknown> m_site;
};

struct Factory : winrt::implements<Factory, IClassFactory>
{
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID iid, void** out) noexcept override try
    {
        *out = nullptr;
        return outer ? CLASS_E_NOAGGREGATION : HRESULT(winrt::make<Tap>().as(iid, out));
    }
    catch (...) { return winrt::to_hresult(); }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL) noexcept override { return S_OK; }
};

STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void** out) try
{
    *out = nullptr;
    return clsid == CLSID_Tap ? HRESULT(winrt::make<Factory>().as(iid, out)) : CLASS_E_CLASSNOTAVAILABLE;
}
catch (...) { return winrt::to_hresult(); }

STDAPI DllCanUnloadNow() { return S_FALSE; }

static void Run()
{
    // Dos copias de la DLL en el mismo Explorer se pelearian por el fondo: solo sigue la primera.
    wchar_t once[48];
    swprintf_s(once, L"Local\\better-taskbar-dll-%lu", GetCurrentProcessId());
    CreateMutexW(nullptr, FALSE, once);
    if (GetLastError() == ERROR_ALREADY_EXISTS) return;

    wchar_t dllPath[MAX_PATH];
    if (!GetModuleFileNameW(g_module, dllPath, MAX_PATH)) return;
    wcscpy_s(g_dir, dllPath);
    if (auto slash = wcsrchr(g_dir, L'\\')) slash[1] = 0;
    g_config = ReadConfig();

    HMODULE xaml = LoadLibraryExW(L"Windows.UI.Xaml.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto init = xaml ? reinterpret_cast<decltype(&InitializeXamlDiagnosticsEx)>(GetProcAddress(xaml, "InitializeXamlDiagnosticsEx")) : nullptr;
    if (!init) return;

    HRESULT hr = E_FAIL;
    for (int round = 0; round < 240 && FAILED(hr); ++round)
    {
        if (round) Sleep(500); // XAML aun no ha arrancado: hasta 2 minutos de margen
        // XAML numera sus conexiones y no dice cual es la buena, asi que cada ronda las prueba todas.
        // Solo se puede inicializar una vez por hilo, de ahi el hilo nuevo.
        std::thread([&] {
            for (int i = 1; i <= 32; ++i)
            {
                wchar_t name[40];
                swprintf_s(name, L"VisualDiagConnection%d", i);
                hr = init(name, GetCurrentProcessId(), nullptr, dllPath, CLSID_Tap, nullptr);
                if (hr != HRESULT_FROM_WIN32(ERROR_NOT_FOUND)) break;
            }
        }).join();
    }
    if (SUCCEEDED(hr)) WatchConfig();
}

// Windows llama a esta funcion en el hilo de la barra, ya dentro de Explorer.
extern "C" LRESULT CALLBACK HookProc(int code, WPARAM wParam, LPARAM lParam)
{
    static std::atomic_flag started;
    if (!started.test_and_set())
    {
        HMODULE self; // mantener la DLL cargada al quitar el hook
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&HookProc), &self);
        if (HANDLE thread = CreateThread(nullptr, 0, [](void*) -> DWORD { try { Run(); } catch (...) {} return 0; }, nullptr, 0, nullptr))
            CloseHandle(thread);
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}
