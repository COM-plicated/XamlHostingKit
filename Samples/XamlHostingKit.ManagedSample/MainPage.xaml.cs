using System.Diagnostics.CodeAnalysis;
using System.Numerics;
using Windows.Foundation.Metadata;
using Windows.UI.Composition;
using Windows.UI.Popups;
using Windows.UI.Xaml;
using Windows.UI.Xaml.Controls;
using Windows.UI.Xaml.Hosting;
using WinRT;

// The Blank Page item template is documented at https://go.microsoft.com/fwlink/?LinkId=234238

namespace XamlHostingKit.ManagedSample
{
    /// <summary>
    /// An empty page that can be used on its own or navigated to within a Frame.
    /// </summary>
    public sealed partial class MainPage : Page
    {
        private static readonly bool IsWebViewExecutionModeAvailable = ((Func<bool>)(() =>
        {
            try
            {
                return ApiInformation.IsTypePresent("Windows.UI.Xaml.Controls.WebViewExecutionMode");
            }
            catch
            {
                return false;
            }
        }))();

        private static readonly bool IsContentDialogAvailable = ((Func<bool>)(() =>
        {
            try
            {
                return ApiInformation.IsTypePresent("Windows.UI.Xaml.Controls.ContentDialog");
            }
            catch
            {
                return false;
            }
        }))();

        private static readonly bool IsHostBackdropAvailable = ((Func<bool>)(() =>
        {
            try
            {
                return ApiInformation.IsMethodPresent("Windows.UI.Composition.Compositor", nameof(Compositor.CreateHostBackdropBrush));
            }
            catch
            {
                return false;
            }
        }))();

        public MainPage()
        {
            this.InitializeComponent();
        }

        [SuppressMessage("Interoperability", "CA1416")]
        private void Page_Loaded(object sender, RoutedEventArgs e)
        {
            WebView wv = IsWebViewExecutionModeAvailable ? new(WebViewExecutionMode.SeparateThread) : new();

            if (IsWebViewExecutionModeAvailable)
            {
                //wv.Source = new("ms-appx-web:///test.html"),
                wv.Source = new("https://gist.github.com/user-attachments/assets/3e03fe73-4af4-48d7-ade6-a2af4403dbb7");
            }

            wv.VerticalAlignment = VerticalAlignment.Center;
            wv.HorizontalAlignment = HorizontalAlignment.Center;
            wv.Width = 400;
            wv.Height = 400;
            wv.Margin = new Thickness(0, 20, 0, 0);

            // yeah, this has to be after W/H are set or otherwise the WV layout (sometimes) gets funny for some reasons...
            // the opposite applies to wv.Source = ...;
            if (!IsWebViewExecutionModeAvailable) 
            {
                // For Win8.1:
                wv.NavigateToString(
                    """
                    <html>
                    <head>
                        <style>
                            html, body { margin: 0; padding: 0; width: 100%; height: 100%; overflow: hidden; background: #000; }
                            video { position: absolute; top: 0; left: 0; width: 100%; height: 100%; }
                        </style>
                    </head>
                    <body>
                        <video src="https://gist.github.com/user-attachments/assets/3e03fe73-4af4-48d7-ade6-a2af4403dbb7" autoplay controls></video>
                    </body>
                    </html>
                    """);
            }

            panel.Children.Add(wv);

            if (IsHostBackdropAvailable)
            {
                var compositor = Window.Current.Compositor;
                var spriteVisual = compositor.CreateSpriteVisual();
                spriteVisual.Brush = compositor.CreateHostBackdropBrush();
                spriteVisual.RelativeSizeAdjustment = Vector2.One;

                ElementCompositionPreview.SetElementChildVisual(hostBackdropBox, spriteVisual);
                hostBackdropBox.Visibility = Visibility.Visible;
            }
        }

        private void Button_Click(object sender, RoutedEventArgs e)
        {
            XamlApplication.CreateNewWindow(new() { Title = "XamlHostingKit Secondary Window" }, (p) =>
            {
                var window = XamlWindow.Current;

                Frame frame = new();
                frame.Navigate(typeof(SecondaryPage));
                window.Content = frame;

                window.Show();
            });
        }

        [DynamicWindowsRuntimeCast(typeof(CheckBox))]
        private void CheckBox_Click(object sender, RoutedEventArgs e)
        {
            var checkBox = (CheckBox)sender;
            if (checkBox.IsChecked == true)
            {
                XamlWindow.Current.Closing += WindowClosing;
            }
            else
            {
                XamlWindow.Current.Closing -= WindowClosing;
            }
        }

        private async void WindowClosing(XamlWindow sender, WindowClosingEventArgs args)
        {
            var deferral = args.GetDeferral();

            if (IsContentDialogAvailable)
            {
                var dialog = new ContentDialog()
                {
                    Title = "Window Closing",
                    Content = "Are you sure you want to close this window?",
                    PrimaryButtonText = "Yes",
                    SecondaryButtonText = "No"
                };

                args.Cancel = await dialog.ShowAsync() != ContentDialogResult.Primary;
            }
            else
            {
                var dialog = new MessageDialog("Are you sure you want to close this window?", "Window Closing")
                {
                    Commands =
                    {
                        new UICommand("Yes") { Id = 0 },
                        new UICommand("No")  { Id = 1 }
                    },
                    DefaultCommandIndex = 0,
                    CancelCommandIndex = 1
                };

                args.Cancel = (int)(await dialog.ShowAsync()).Id != 0;
            }

            deferral.Complete();
        }
    }
}
