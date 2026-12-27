# NOT_IMPLEMENTED.md — Features Deferred to Milestone 2 (Windows x64 / Native Win32)

This document lists **exclusively** the ClearWin+ features and symbols that are intentionally
not implemented on macOS ARM64 because they depend on Windows/Win32-specific OS APIs, handles,
or toolchains and must wait for **Milestone 2 (Phases 14–16: Windows x64 `gfortran` & Intel `ifx`/`ifort`)**.

Every entry below is machine-verified against [`docs/clearwin_parity_matrix.json`](docs/clearwin_parity_matrix.json)
by running `python3 scripts/check_parity.py`. Any cross-platform ClearWin+ symbol that is missing,
mismatched, or has wrong semantics is **not** listed here—it is tracked as a **Milestone 1 defect**
in `docs/clearwin_parity_matrix.json`.

---

## 1. Windows x64 Toolchains & Native Win32 Backend (Phases 14–16)

- Windows x64 CMake toolchain support for MinGW-w64 `gfortran` and Intel Fortran (`ifx` / `ifort`)
- DLL symbol export/import (`OFUI_API` / `clearwin64.dll` ABI compatibility)
- Native Win32 C17 PAL backend (`src/backends/win32/`): Win32 message pump, `HWND` controls, Common Controls, GDI/GDI+, WGL OpenGL, Win32 Common Dialogs, Win32 PrintDlgW, native EMF/WMF metafiles, Windows Registry, HtmlHelp `.chm`, DDEML, and pure-C17 COM/ActiveX hosting

---

## 2. Win32-Only ClearWin+ Reference Symbols (97 symbols)

### Win32-Only Format Codes (`%xx`) (16)

| Symbol | Official Purpose / Win32 Dependency | Reference |
| :--- | :--- | :--- |
| `%di` | Win32 .rc dialog resource template | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_di.aspx) |
| `%dw` | Win32 owner-draw raw HWND/HDC graphics area | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_dw.aspx) |
| `%ew` | Win32 WM_QUERYENDSESSION / Windows shutdown callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_ew.aspx) |
| `%fh` | Supply raw Win32 HFONT handle | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_fh.aspx) |
| `%gf` | Return raw Win32 HFONT handle | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_gf.aspx) |
| `%hw` | Return raw Win32 HWND handle of window | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_hw.aspx) |
| `%lc` | Return raw Win32 HWND handle of last control | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_lc.aspx) |
| `%mg` | Raw Win32 WndProc message hook callback (HWND/MSG/WPARAM/LPARAM) | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_mg.aspx) |
| `%nc` | Win32 RegisterClass window class name | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_nc.aspx) |
| `%ns` | Win32 disable Windows screen saver | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_ns.aspx) |
| `%rm` | Win32 RegisterWindowMessage external IPC message handler | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_rm.aspx) |
| `%sm` | Win32 Modify System Menu (Alt+Space window menu) | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_sm.aspx) |
| `%sv` | Win32 Windows Screen Saver (.scr) mode | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_sv.aspx) |
| `%ti` | Win32 Windows Taskbar notification tray icon (Shell_NotifyIcon) | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_ti.aspx) |
| `%wb` | Win32 embedded Internet Explorer / WebBrowser ActiveX control | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_wb.aspx) |
| `%wi` | Win32 ClearWin+ interactive Window Designer mode | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/formats/_wi.aspx) |

### Win32-Only `WINOP@` / `%pl` Options (2)

| Symbol | Official Purpose / Win32 Dependency | Reference |
| :--- | :--- | :--- |
| `%pl[title_hfont]` | Win32 HFONT handle for title via winop_hdl@ | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/simplepl/native.aspx) |
| `%pl[user_drawn]` | 32-bit simple.dll direct SIMPLEPLOT user callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/simplepl/native.aspx) |

### Win32-Only `CLEARWIN_INFO@` Keys (16)

| Symbol | Official Purpose / Win32 Dependency | Reference |
| :--- | :--- | :--- |
| `CALL_BACK_WINDOW` | Win32 HWND of main window generating callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `CURRENT_CONTROL` | Win32 HWND of control generating callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `CURSOR_WINDOW` | Win32 HWND of control under cursor (ADD_CURSOR_MONITOR@) | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `EXTENDED_ERROR` | Win32 CommDlgExtendedError() result | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `FOCUSSED_WINDOW` | Win32 HWND of control with keyboard focus (ADD_FOCUS_MONITOR@) | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `FOCUS_WINDOW` | Win32 HWND of window with focus | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `GRAPHICS_DC` | Win32 HDC during %dw[user_resize] callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `GRAPHICS_HDC` | Win32 HDC of current drawing surface | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `LATEST_FORMATTED_WINDOW` | Win32 HWND of most recently created formatted window | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `LATEST_WINDOW` | Alias for LATEST_FORMATTED_WINDOW (Win32 HWND) | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `MESSAGE_HWND` | Win32 HWND in %mg message callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `MESSAGE_LPARAM` | Win32 LPARAM in %mg message callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `MESSAGE_MSG` | Win32 MSG in %mg message callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `MESSAGE_WPARAM` | Win32 WPARAM in %mg message callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `OPENGL_DEVICE_CONTEXT` | Win32 HDC for current %og region | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |
| `TOOLTIP_HWND` | Win32 HWND of current tooltip | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_info_.aspx) |

### Win32-Only `CLEARWIN_STRING@` Keys (1)

| Symbol | Official Purpose / Win32 Dependency | Reference |
| :--- | :--- | :--- |
| `MESSAGE_TEXT` | Text sent via Win32 SEND_TEXT_MESSAGE@ | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_string_.aspx) |

### Win32-Only `CALLBACK_REASON` Values (3)

| Symbol | Official Purpose / Win32 Dependency | Reference |
| :--- | :--- | :--- |
| `MESSAGE_HOOK` | %mg Win32 message hook callback | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_string_.aspx) |
| `QUERY_SHUTDOWN` | %ew Win32 shutdown query | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_string_.aspx) |
| `USER_MESSAGE` | %rm external Win32 message received | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/clearwin_string_.aspx) |

### Win32-Only Standard Callbacks (2)

| Symbol | Official Purpose / Win32 Dependency | Reference |
| :--- | :--- | :--- |
| `HELP_ON_HELP` | Win32-specific standard callback deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/callback/help_on_help.aspx) |
| `HTML_PRINTER_OPEN` | Win32-specific standard callback deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/callback/html_printer_open.aspx) |

### Win32-Only ClearWin+ Library Routines (57)

| Symbol | Official Purpose / Win32 Dependency | Reference |
| :--- | :--- | :--- |
| `ADD_HYPERTEXT_RESOURCE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/add_hypertext_resource_.aspx) |
| `CHANGE_PEN@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/change_pen_.aspx) |
| `CLOSE_CD_TRAY@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/close_cd_tray_.aspx) |
| `DEFINE_FILE_EXTENSION@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/define_file_extension_.aspx) |
| `DIB_PAINT@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/dib_paint_.aspx) |
| `DISPLAY_DIB_BLOCK@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/display_dib_block_.aspx) |
| `DOWNLOAD@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/download_.aspx) |
| `GET_BITMAP_DC@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/get_bitmap_dc_.aspx) |
| `GET_CURRENT_DC@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/get_current_dc_.aspx) |
| `GET_DIB_BLOCK@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/get_dib_block_.aspx) |
| `GET_DIB_SIZE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/get_dib_size_.aspx) |
| `GET_SCREEN_DIB@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/get_screen_dib_.aspx) |
| `GET_TRACK_LENGTH@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/get_track_length_.aspx) |
| `LOADRESOURCE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/loadresource.aspx) |
| `MAP_FILE_FOR_READING@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/map_file_for_reading_.aspx) |
| `MAP_FILE_FOR_READ_WRITE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/map_file_for_read_write_.aspx) |
| `METAFILE_TO_CLIPBOARD@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/metafile_to_clipboard_.aspx) |
| `MOVIE_PLAYING@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/movie_playing_.aspx) |
| `OPEN_CD_TRAY@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/open_cd_tray_.aspx) |
| `OPEN_GL_PRINTER1@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/open_gl_printer1_.aspx) |
| `OPEN_GL_PRINTER@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/open_gl_printer_.aspx) |
| `PLAY_AUDIO_CD@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/play_audio_cd_.aspx) |
| `PLAY_CLIPBOARD_METAFILE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/play_clipboard_metafile_.aspx) |
| `PLAY_SOUND_RESOURCE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/play_sound_resource_.aspx) |
| `PRINT_DIB@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/print_dib_.aspx) |
| `PRINT_OPENGL_IMAGE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/print_opengl_image_.aspx) |
| `PUT_DIB_BLOCK@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/put_dib_block_.aspx) |
| `READ_URL@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/read_url_.aspx) |
| `RECORD_SOUND@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/record_sound_.aspx) |
| `RECOVER_DIB_BLOCK@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/recover_dib_block_.aspx) |
| `RELEASE_BITMAP_DC@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/release_bitmap_dc_.aspx) |
| `RELEASE_SCREEN_DIB@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/release_screen_dib_.aspx) |
| `REPLY_TO_TEXT_MESSAGE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/reply_to_text_message_.aspx) |
| `SCC_LIB_VERSION@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/scc_lib_version_.aspx) |
| `SEND_TEXT_MESSAGE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/send_text_message_.aspx) |
| `SETDPIAWARENESS@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/setdpiawareness_.aspx) |
| `SET_CD_POSITION@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/set_cd_position_.aspx) |
| `SET_INTERNET_CB@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/read_url_.aspx) |
| `SET_INTERNET_PARAM@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/read_url_.aspx) |
| `SET_OLD_RESIZE_MECHANISM@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/set_old_resize_mechanism_.aspx) |
| `SHOW_MOVIE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/show_movie_.aspx) |
| `SOUND_RECORDING@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/sound_recording_.aspx) |
| `START_CLEARWIN_PLAYBACK@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/ideas/recordingmouseandkeyboardevents.aspx) |
| `START_CLEARWIN_RECORDER@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/ideas/recordingmouseandkeyboardevents.aspx) |
| `STOP_AUDIO_CD@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/stop_audio_cd_.aspx) |
| `STOP_CLEARWIN_RECORDER@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/ideas/recordingmouseandkeyboardevents.aspx) |
| `SUPPRESS_CMD_BOX@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/suppress_cmd_box_.aspx) |
| `UNMAP_FILE@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/unmap_file_.aspx) |
| `USE_GDIPLUS@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/use_gdiplus_.aspx) |
| `USE_GDIPLUS_IMAGE_FILES@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/use_gdiplus_image_files_.aspx) |
| `USE_OLD_PRINT_DIALOG@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/printer/customisingtheprinterdialogbox.aspx) |
| `USE_RESOURCE_LIBRARY@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/use_resource_library_.aspx) |
| `USE_URL@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/use_url_.aspx) |
| `USE_WINDOWS95_FONT@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/use_windows95_font_.aspx) |
| `WBCOMMAND@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/wbcommand_.aspx) |
| `WINDOWS_95_FUNCTIONALITY@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/library/windows_95_functionality_.aspx) |
| `WINOP_HDL@` | Windows/Win32-specific routine deferred to Milestone 2. | [Silverfrost Docs](https://www.silverfrost.com/ftn95-help/clearwinp/simplepl/native.aspx) |
