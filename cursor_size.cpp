#include <gtk/gtk.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <cmath>

#if defined(__linux__)
    #include <gio/gio.h>
    #include <X11/Xcursor/Xcursor.h>
#elif defined(_WIN32)
    #include <windows.h>
#elif defined(__APPLE__)
    #include <CoreFoundation/CoreFoundation.h>
    #include <ApplicationServices/ApplicationServices.h>
#endif

namespace Platform {

struct ImageRGBA {
    int width = 0;
    int height = 0;
    std::vector<guchar> pixels;
};

int getCursorSize() {
#if defined(__linux__)
    GSettings* settings = g_settings_new("org.gnome.desktop.interface");
    if (!settings) return 24;
    int size = g_settings_get_int(settings, "cursor-size");
    g_object_unref(settings);
    return size > 0 ? size : 24;
#elif defined(_WIN32)
    DWORD size = 32;
    DWORD dataSize = sizeof(size);
    RegGetValueW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", L"CursorBaseSize", RRF_RT_REG_DWORD, nullptr, &size, &dataSize);
    return static_cast<int>(size);
#elif defined(__APPLE__)
    CFPropertyListRef val = CFPreferencesCopyAppValue(CFSTR("mouseDriverCursorSize"), CFSTR("com.apple.universalaccess"));
    double scale = 1.0;
    if (val) {
        if (CFGetTypeID(val) == CFNumberGetTypeID()) {
            CFNumberGetValue(static_cast<CFNumberRef>(val), kCFNumberDoubleType, &scale);
        }
        CFRelease(val);
    }
    return static_cast<int>(std::round(scale * 32.0));
#else
    return 24;
#endif
}

bool setCursorSize(int size) {
#if defined(__linux__)
    GSettings* settings = g_settings_new("org.gnome.desktop.interface");
    if (!settings) return false;
    bool ok = g_settings_set_int(settings, "cursor-size", size);
    g_settings_sync();
    g_object_unref(settings);
    return ok;
#elif defined(_WIN32)
    DWORD dwSize = static_cast<DWORD>(size);
    LSTATUS status = RegSetKeyValueW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", L"CursorBaseSize", REG_DWORD, &dwSize, sizeof(dwSize));
    if (status != ERROR_SUCCESS) return false;
    return SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
#elif defined(__APPLE__)
    double scale = static_cast<double>(size) / 32.0;
    if (scale < 1.0) scale = 1.0;
    if (scale > 4.0) scale = 4.0;
    CFNumberRef num = CFNumberCreate(kCFAllocatorDefault, kCFNumberDoubleType, &scale);
    CFPreferencesSetAppValue(CFSTR("mouseDriverCursorSize"), num, CFSTR("com.apple.universalaccess"));
    CFRelease(num);
    bool synced = CFPreferencesAppSynchronize(CFSTR("com.apple.universalaccess"));
    std::system("killall cfprefsd >/dev/null 2>&1");
    return synced;
#else
    return false;
#endif
}

ImageRGBA getCursorImage(int size) {
    ImageRGBA img;
#if defined(__linux__)
    GSettings* settings = g_settings_new("org.gnome.desktop.interface");
    if (!settings) return img;
    char* theme_name = g_settings_get_string(settings, "cursor-theme");
    g_object_unref(settings);
    if (!theme_name) return img;

    XcursorImage* cursor_img = XcursorLibraryLoadImage("left_ptr", theme_name, size);
    g_free(theme_name);
    if (!cursor_img) return img;
    img.width = cursor_img->width;
    img.height = cursor_img->height;
    img.pixels.resize(img.width * img.height * 4);

    for (int i = 0; i < img.width * img.height; ++i) {
        XcursorPixel p = cursor_img->pixels[i];
        img.pixels[i * 4 + 0] = (p >> 16) & 0xFF;
        img.pixels[i * 4 + 1] = (p >> 8)  & 0xFF;
        img.pixels[i * 4 + 2] = p & 0xFF;
        img.pixels[i * 4 + 3] = (p >> 24) & 0xFF;
    }
    XcursorImageDestroy(cursor_img);
#elif defined(_WIN32)
    HCURSOR hCursor = static_cast<HCURSOR>(LoadImageW(nullptr, MAKEINTRESOURCEW(32512), IMAGE_CURSOR, size, size, LR_SHARED));
    if (!hCursor) return img;
    HDC screenDC = GetDC(nullptr);
    HDC memDC = CreateCompatibleDC(screenDC);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP hBmp = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (hBmp && bits) {
        HGDIOBJ oldBmp = SelectObject(memDC, hBmp);
        DrawIconEx(memDC, 0, 0, hCursor, size, size, 0, nullptr, DI_NORMAL);
        img.width = size;
        img.height = size;
        img.pixels.resize(size * size * 4);
        const guchar* bgra = static_cast<const guchar*>(bits);
        for (int i = 0; i < size * size; ++i) {
            img.pixels[i * 4 + 0] = bgra[i * 4 + 2];
            img.pixels[i * 4 + 1] = bgra[i * 4 + 1];
            img.pixels[i * 4 + 2] = bgra[i * 4 + 0];
            img.pixels[i * 4 + 3] = bgra[i * 4 + 3];
        }
        SelectObject(memDC, oldBmp);
        DeleteObject(hBmp);
    }
    DeleteDC(memDC);
    ReleaseDC(nullptr, screenDC);
#elif defined(__APPLE__)
    img.width = size;
    img.height = size;
    img.pixels.assign(size * size * 4, 0);
    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx = CGBitmapContextCreate(img.pixels.data(), size, size, 8, size * 4, colorSpace, kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(colorSpace);
    if (ctx) {
        double s = static_cast<double>(size) / 32.0;
        CGContextTranslateCTM(ctx, 0, size);
        CGContextScaleCTM(ctx, s, -s);
        CGContextBeginPath(ctx);
        CGContextMoveToPoint(ctx, 6, 4);
        CGContextAddLineToPoint(ctx, 6, 25);
        CGContextAddLineToPoint(ctx, 11, 20);
        CGContextAddLineToPoint(ctx, 15, 28);
        CGContextAddLineToPoint(ctx, 18, 26.5);
        CGContextAddLineToPoint(ctx, 14, 18.5);
        CGContextAddLineToPoint(ctx, 21, 18.5);
        CGContextClosePath(ctx);
        CGContextSetRGBFillColor(ctx, 0.0, 0.0, 0.0, 1.0);
        CGContextSetRGBStrokeColor(ctx, 1.0, 1.0, 1.0, 1.0);
        CGContextSetLineWidth(ctx, 1.8);
        CGContextDrawPath(ctx, kCGPathFillStroke);
        CGContextRelease(ctx);
    }
#endif
    return img;
}

void updateAppIcon(GdkTexture* texture) {
#if defined(__linux__)
    if (!texture) return;
    const char* home = g_get_home_dir();
    std::string icon_dir = std::string(home) + "/.local/share/icons/hicolor/64x64/apps";
    g_mkdir_with_parents(icon_dir.c_str(), 0755);
    std::string icon_path = icon_dir + "/org.example.cursorsize.png";
    gdk_texture_save_to_png(texture, icon_path.c_str());
    std::string cache_dir = std::string(home) + "/.local/share/icons/hicolor";
    std::string cmd = "gtk-update-icon-cache -f -t \"" + cache_dir + "\" >/dev/null 2>&1";
    std::system(cmd.c_str());
#else
    (void)texture;
#endif
}

} // namespace Platform

struct AppWidgets {
    GtkWidget* spin_button;
    GtkWidget* status_label;
    GtkWidget* preview_picture;
};

static GdkTexture* create_cursor_texture(int size) {
    Platform::ImageRGBA img = Platform::getCursorImage(size);
    if (img.width <= 0 || img.height <= 0 || img.pixels.empty()) return nullptr;
    gsize byte_len = img.pixels.size();
    guchar* data = static_cast<guchar*>(g_memdup2(img.pixels.data(), byte_len));
    GBytes* bytes = g_bytes_new_take(data, byte_len);
    GdkTexture* texture = gdk_memory_texture_new(img.width, img.height, GDK_MEMORY_R8G8B8A8, bytes, img.width * 4);
    g_bytes_unref(bytes);
    return texture;
}

static void update_cursor_preview(AppWidgets* widgets) {
    int size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(widgets->spin_button));
    GdkTexture* texture = create_cursor_texture(size);
    if (texture) {
        gtk_picture_set_paintable(GTK_PICTURE(widgets->preview_picture), GDK_PAINTABLE(texture));
        g_object_unref(texture);
    }
}

static void on_spin_value_changed(GtkSpinButton*, gpointer user_data) {
    update_cursor_preview(static_cast<AppWidgets*>(user_data));
}

static void on_apply_clicked(GtkButton*, gpointer user_data) {
    AppWidgets* widgets = static_cast<AppWidgets*>(user_data);
    int new_size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(widgets->spin_button));
    if (Platform::setCursorSize(new_size)) {
        char* msg = g_strdup_printf("Установлен размер: %d px", new_size);
        gtk_label_set_text(GTK_LABEL(widgets->status_label), msg);
        g_free(msg);
    } else {
        gtk_label_set_text(GTK_LABEL(widgets->status_label), "Ошибка при сохранении!");
    }
}

static void activate(GtkApplication* app, gpointer user_data) {
    AppWidgets* widgets = static_cast<AppWidgets*>(user_data);
    GdkTexture* icon_tex = create_cursor_texture(64);
    Platform::updateAppIcon(icon_tex);
    if (icon_tex) g_object_unref(icon_tex);

    GtkWidget* window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Размер курсора");
    gtk_window_set_default_size(GTK_WINDOW(window), 320, 340);
    gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
    gtk_window_set_default_icon_name("org.example.cursorsize");

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(box, 20);
    gtk_widget_set_margin_bottom(box, 20);
    gtk_widget_set_margin_start(box, 20);
    gtk_widget_set_margin_end(box, 20);
    gtk_window_set_child(GTK_WINDOW(window), box);

    GtkWidget* preview_frame = gtk_frame_new(nullptr);
    gtk_widget_set_size_request(preview_frame, 140, 140);
    gtk_widget_set_halign(preview_frame, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(box), preview_frame);

    widgets->preview_picture = gtk_picture_new();
    gtk_picture_set_content_fit(GTK_PICTURE(widgets->preview_picture), GTK_CONTENT_FIT_SCALE_DOWN);
    gtk_widget_set_halign(widgets->preview_picture, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(widgets->preview_picture, GTK_ALIGN_CENTER);
    gtk_frame_set_child(GTK_FRAME(preview_frame), widgets->preview_picture);

    GtkWidget* label = gtk_label_new("Выберите размер курсора (px):");
    gtk_box_append(GTK_BOX(box), label);

    widgets->spin_button = gtk_spin_button_new_with_range(16, 128, 8);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(widgets->spin_button), Platform::getCursorSize());
    g_signal_connect(widgets->spin_button, "value-changed", G_CALLBACK(on_spin_value_changed), widgets);
    gtk_box_append(GTK_BOX(box), widgets->spin_button);

    update_cursor_preview(widgets);

    GtkWidget* apply_btn = gtk_button_new_with_label("Применить");
    gtk_widget_add_css_class(apply_btn, "suggested-action");
    g_signal_connect(apply_btn, "clicked", G_CALLBACK(on_apply_clicked), widgets);
    gtk_box_append(GTK_BOX(box), apply_btn);

    widgets->status_label = gtk_label_new("");
    gtk_box_append(GTK_BOX(box), widgets->status_label);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char* argv[]) {
    AppWidgets widgets;
    GtkApplication* app = gtk_application_new("org.example.cursorsize", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), &widgets);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
