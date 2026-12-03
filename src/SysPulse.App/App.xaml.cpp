#include "pch.h"
#include "App.xaml.h"
#include "MainWindow.xaml.h"
#if __has_include("XamlMetaDataProvider.h")
#include "XamlMetaDataProvider.h"
#endif
#if __has_include("XamlMetaDataProvider.g.cpp")
#include "XamlMetaDataProvider.g.cpp"
#endif

namespace winrt::SysPulse::implementation
{
    using namespace winrt;
    using namespace winrt::Microsoft::UI::Xaml;

    App::App()
    {
        InitializeComponent();
    }

    void App::OnLaunched(LaunchActivatedEventArgs const&)
    {
        m_window = make<MainWindow>();
        m_window.Activate();
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    ::winrt::Microsoft::UI::Xaml::Application::Start(
        [](auto&&)
        {
            ::winrt::make<::winrt::SysPulse::implementation::App>();
        });
    return 0;
}
