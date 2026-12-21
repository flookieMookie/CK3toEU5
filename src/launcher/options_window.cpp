#include "options_window.hpp"

#include <commctrl.h>

#include <algorithm>
#include <vector>

#include "launcher_core.hpp"
#include "theme.hpp"
#include "wide_text.hpp"

namespace
{
const wchar_t* const kOptionsClass = L"CK3toEU5Options";
constexpr int kDefaultsId = 200;

std::string TextOf(HWND control)
{
   std::wstring text(static_cast<std::size_t>(GetWindowTextLengthW(control)) + 1, L'\0');
   text.resize(static_cast<std::size_t>(GetWindowTextW(control, text.data(), static_cast<int>(text.size()))));
   return launcher::Narrow(text);
}

struct OptionsWindow
{
   HWND owner = nullptr;
   HWND window = nullptr;
   HWND hint = nullptr;
   HWND defaults = nullptr;
   HWND ok = nullptr;
   HWND cancel = nullptr;
   // One of each for every option, in the order of launcher::Options().
   std::vector<HWND> labels;
   std::vector<HWND> choices;
   UINT dpi = 96;
   launcher::Palette palette;
   HBRUSH background = nullptr;
   HBRUSH field = nullptr;
   std::map<std::string, std::string> chosen;
   bool accepted = false;
   bool done = false;

   [[nodiscard]] int Scale(const int pixels) const { return MulDiv(pixels, static_cast<int>(dpi), 96); }

   // How tall the window's inside has to be for every option.
   [[nodiscard]] int Height() const
   {
      return Scale(12 + 24 + 8) + static_cast<int>(launcher::Options().size()) * Scale(32) + Scale(8 + 28 + 12);
   }

   void Layout() const
   {
      RECT client{};
      GetClientRect(window, &client);
      const int margin = Scale(12);
      const int button_width = Scale(110);
      const int button_height = Scale(28);
      const int label_width = Scale(270);
      const int inner = client.right - 2 * margin;
      MoveWindow(hint, margin, margin, inner, Scale(24), TRUE);
      int y = margin + Scale(32);
      for (std::size_t index = 0; index < labels.size(); ++index)
      {
         MoveWindow(labels[index], margin, y, label_width, Scale(24), TRUE);
         // A drop-down's height is that of its opened list.
         MoveWindow(choices[index], margin + label_width, y, inner - label_width, Scale(200), TRUE);
         y += Scale(32);
      }
      const int buttons_top = client.bottom - margin - button_height;
      MoveWindow(defaults, margin, buttons_top, button_width, button_height, TRUE);
      MoveWindow(cancel, client.right - margin - button_width, buttons_top, button_width, button_height, TRUE);
      MoveWindow(ok,
          client.right - margin - 2 * button_width - Scale(8),
          buttons_top,
          button_width,
          button_height,
          TRUE);
   }

   void Show(const std::map<std::string, std::string>& values) const
   {
      const auto& options = launcher::Options();
      for (std::size_t index = 0; index < options.size(); ++index)
      {
         const auto& option = options[index];
         const auto value = launcher::OptionValue(option, values);
         const auto choice = std::ranges::find(option.choices, value, &launcher::OptionChoice::value);
         if (choice != option.choices.end())
         {
            SendMessageW(choices[index],
                CB_SETCURSEL,
                static_cast<WPARAM>(std::ranges::distance(option.choices.begin(), choice)),
                0);
         }
         else
         {
            SetWindowTextW(choices[index], launcher::Widen(value).c_str());
         }
      }
   }

   void Close(const bool accept)
   {
      if (accept)
      {
         const auto& options = launcher::Options();
         for (std::size_t index = 0; index < options.size(); ++index)
         {
            // What the box reads is one of the choices, or something the player typed.
            const auto text = TextOf(choices[index]);
            const auto choice =
                std::ranges::find_if(options[index].choices, [&text](const launcher::OptionChoice& candidate) {
                   return launcher::Translate(candidate.label) == text;
                });
            chosen[options[index].key] = choice == options[index].choices.end() ? text : choice->value;
         }
      }
      accepted = accept;
      done = true;
      EnableWindow(owner, TRUE);
      DestroyWindow(window);
   }
};

LRESULT CALLBACK OptionsProcedure(HWND window, const UINT message, const WPARAM wparam, const LPARAM lparam)
{
   if (message == WM_NCCREATE)
   {
      SetWindowLongPtrW(window,
          GWLP_USERDATA,
          reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams));
   }
   auto* options = reinterpret_cast<OptionsWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
   if (options == nullptr || options->background == nullptr)
   {
      return DefWindowProcW(window, message, wparam, lparam);
   }
   auto* context = reinterpret_cast<HDC>(wparam);
   switch (message)
   {
      case WM_ERASEBKGND:
      {
         RECT client{};
         GetClientRect(window, &client);
         FillRect(context, &client, options->background);
         return 1;
      }
      case WM_CTLCOLORSTATIC:
      case WM_CTLCOLORBTN:
         SetBkColor(context, options->palette.window);
         SetTextColor(context,
             reinterpret_cast<HWND>(lparam) == options->hint ? options->palette.gray : options->palette.text);
         return reinterpret_cast<LRESULT>(options->background);
      case WM_CTLCOLOREDIT:
      case WM_CTLCOLORLISTBOX:
         SetBkColor(context, options->palette.field);
         SetTextColor(context, options->palette.text);
         return reinterpret_cast<LRESULT>(options->field);
      case WM_COMMAND:
         switch (LOWORD(wparam))
         {
            case IDOK:
               options->Close(true);
               break;
            case IDCANCEL:
               options->Close(false);
               break;
            case kDefaultsId:
               options->Show({});
               break;
            default:
               break;
         }
         return 0;
      case WM_CLOSE:
         options->Close(false);
         return 0;
      default:
         return DefWindowProcW(window, message, wparam, lparam);
   }
}
}  // namespace

std::optional<std::map<std::string, std::string>> launcher::ChooseOptions(HWND owner,
    const std::map<std::string, std::string>& chosen,
    HFONT font,
    const bool dark)
{
   auto* instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner, GWLP_HINSTANCE));
   WNDCLASSEXW window_class{};
   window_class.cbSize = sizeof(window_class);
   window_class.lpfnWndProc = &OptionsProcedure;
   window_class.hInstance = instance;
   window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
   window_class.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
   window_class.lpszClassName = kOptionsClass;
   RegisterClassExW(&window_class);  // fails harmlessly the second time the window is opened

   OptionsWindow options;
   options.owner = owner;
   options.dpi = GetDpiForWindow(owner);
   options.palette = PaletteFor(dark);
   options.background = CreateSolidBrush(options.palette.window);
   options.field = CreateSolidBrush(options.palette.field);

   constexpr DWORD kStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU;
   constexpr DWORD kExtendedStyle = WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT;
   RECT size{0, 0, options.Scale(700), options.Height()};
   AdjustWindowRectExForDpi(&size, kStyle, FALSE, kExtendedStyle, options.dpi);
   RECT owner_area{};
   GetWindowRect(owner, &owner_area);
   const int width = size.right - size.left;
   const int height = size.bottom - size.top;
   HWND window = CreateWindowExW(kExtendedStyle,
       kOptionsClass,
       Tr("More options").c_str(),
       kStyle,
       owner_area.left + (owner_area.right - owner_area.left - width) / 2,
       owner_area.top + (owner_area.bottom - owner_area.top - height) / 2,
       width,
       height,
       owner,
       nullptr,
       instance,
       &options);
   if (window == nullptr)
   {
      DeleteObject(options.background);
      DeleteObject(options.field);
      return std::nullopt;
   }
   options.window = window;
   UseDarkTitleBar(window, dark);

   const auto add = [&](const wchar_t* type, const std::wstring& text, const DWORD style, const int id) {
      HWND control = CreateWindowExW(0,
          type,
          text.c_str(),
          WS_CHILD | WS_VISIBLE | style,
          0,
          0,
          0,
          0,
          window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
          instance,
          nullptr);
      SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
      ThemeControl(control, dark);
      return control;
   };
   options.hint = add(L"STATIC",
       Tr("Every option starts on what suits most games, so change only what you want different."),
       0,
       0);
   for (const auto& option: Options())
   {
      options.labels.push_back(add(L"STATIC", Tr(option.label), SS_LEFT | SS_CENTERIMAGE, 0));
      HWND box = add(L"COMBOBOX",
          L"",
          (option.takes_any_text ? CBS_DROPDOWN | CBS_AUTOHSCROLL : CBS_DROPDOWNLIST) | WS_VSCROLL | WS_TABSTOP,
          0);
      for (const auto& choice: option.choices)
      {
         SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(Tr(choice.label).c_str()));
      }
      options.choices.push_back(box);
   }
   options.defaults = add(L"BUTTON", Tr("Back to defaults"), BS_PUSHBUTTON | WS_TABSTOP, kDefaultsId);
   options.ok = add(L"BUTTON", Tr("OK"), BS_DEFPUSHBUTTON | WS_TABSTOP, IDOK);
   options.cancel = add(L"BUTTON", Tr("Cancel"), BS_PUSHBUTTON | WS_TABSTOP, IDCANCEL);

   options.Layout();
   options.Show(chosen);
   EnableWindow(owner, FALSE);
   ShowWindow(window, SW_SHOW);
   SetFocus(options.ok);

   MSG message{};
   while (!options.done)
   {
      const auto got = GetMessageW(&message, nullptr, 0, 0);
      if (got <= 0)
      {
         // The application is quitting: pass that on to the launcher's own loop.
         if (got == 0)
         {
            PostQuitMessage(static_cast<int>(message.wParam));
         }
         break;
      }
      if (IsDialogMessageW(window, &message) == FALSE)
      {
         TranslateMessage(&message);
         DispatchMessageW(&message);
      }
   }
   DeleteObject(options.background);
   DeleteObject(options.field);
   SetForegroundWindow(owner);
   return options.accepted ? std::optional(options.chosen) : std::nullopt;
}
