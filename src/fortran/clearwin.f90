module clrwin
    use iso_c_binding, only: c_int8_t, c_int16_t, c_int32_t, c_int64_t, c_float, c_double, c_funptr, c_funloc, c_char
    implicit none
    private

    integer(c_int64_t), parameter :: OFUI_CB_MAGIC = int(z'4F46554943424B31', c_int64_t)
    integer(c_int32_t), parameter :: OFUI_CB_SIG_NOARG = 0_c_int32_t
    integer(c_int32_t), parameter :: OFUI_CB_SIG_INT   = 1_c_int32_t
    integer(c_int32_t), parameter :: OFUI_CB_SIG_SLOT  = 2_c_int32_t
    integer, parameter            :: OFUI_F95_CB_MAX   = 64

    type, bind(c), public :: cw_callback_t
        integer(c_int64_t) :: magic
        integer(c_int32_t) :: sig
        integer(c_int32_t) :: slot_id
        type(c_funptr)     :: fn_ptr
    end type cw_callback_t

    type, public :: cw_rfun_t
        integer :: slot_id
    end type cw_rfun_t

    abstract interface
        integer(c_int32_t) function cw_cb_noarg_i() bind(c)
            import c_int32_t
        end function cw_cb_noarg_i

        integer(c_int32_t) function cw_cb_int_i(val) bind(c)
            import c_int32_t
            integer(c_int32_t), value :: val
        end function cw_cb_int_i

        integer function cw_f95_noarg_i()
        end function cw_f95_noarg_i

        real(c_double) function cw_real_fn_i(x) bind(c)
            import c_double
            real(c_double), value :: x
        end function cw_real_fn_i

        real(kind=8) function cw_f95_real_fn_i(x)
            real(kind=8), intent(in) :: x
        end function cw_f95_real_fn_i
    end interface

    type :: cw_f95_slot_t
        procedure(cw_f95_noarg_i), pointer, nopass :: fn => null()
    end type cw_f95_slot_t

    type :: cw_f95_rfun_slot_t
        procedure(cw_f95_real_fn_i), pointer, nopass :: fn => null()
    end type cw_f95_rfun_slot_t

    type(cw_f95_slot_t), save :: g_f95_slots(OFUI_F95_CB_MAX)
    integer, save :: g_f95_next = 0
    integer, save :: g_f95_direct_slot = 1
    type(cw_f95_rfun_slot_t), save :: g_f95_rfun_slot

    public :: cw_cb, cw_cb_int, cw_cb_f95, cw_rfun_f95
    public :: winio$, winio
    public :: winop$, winop
    public :: window_update$, window_update
    public :: clearwin_info$, clearwin_info
    public :: clearwin_string$, clearwin_string
    public :: clearwin_float$, clearwin_float
    public :: set_clearwin_info$, set_clearwin_info
    public :: set_clearwin_string$, set_clearwin_string
    public :: set_clearwin_float$, set_clearwin_float
    public :: abort$, cw_abort
    public :: pause$, cw_pause
    public :: stop$, cw_stop
    public :: stop_when_windows_close$, stop_when_windows_close
    public :: permit_another_callback$, permit_another_callback
    public :: permit_callback_in_window$, permit_callback_in_window
    public :: temporary_yield$, temporary_yield
    public :: yield_program_control$, yield_program_control
    public :: do_command$, do_command
    public :: clearwin_version$, clearwin_version
    public :: clearwin_option$, clearwin_option
    public :: set_clearwin_style$, set_clearwin_style
    public :: winstyle$, winstyle
    public :: start_process$, start_process
    public :: hibyte$, hibyte
    public :: lobyte$, lobyte
    public :: hiword$, hiword
    public :: loword$, loword
    public :: invalid_float$, invalid_float
    public :: invalid_double$, invalid_double
    public :: rgb$, rgb
    public :: nargb$, nargb
    public :: create_window$, create_window
    public :: destroy_window$, destroy_window
    public :: update_window$, update_window
    public :: clear_window$, clear_window
    public :: move_window$, move_window
    public :: resize_window$, resize_window
    public :: get_window_location$, get_window_location
    public :: get_default_window$, get_default_window
    public :: set_default_window$, set_default_window
    public :: get_clearwin_text$, get_clearwin_text
    public :: set_max_dialog_size$, set_max_dialog_size
    public :: set_max_lines$, set_max_lines
    public :: set_all_max_lines$, set_all_max_lines
    public :: set_control_back_colour$, set_control_back_colour
    public :: set_control_text_colour$, set_control_text_colour
    public :: set_control_visibility$, set_control_visibility
    public :: set_float_limits$, set_float_limits
    public :: set_integer_limits$, set_integer_limits
    public :: set_highlighted$, set_highlighted
    public :: set_increment$, set_increment
    public :: unblank_control$, unblank_control
    public :: set_user_data$, set_user_data
    public :: get_user_data$, get_user_data
    public :: unfreeze_window_contents$, unfreeze_window_contents
    public :: progress_bar$, progress_bar
    public :: adjust_ib_sizes$, adjust_ib_sizes
    public :: open_to_window$, open_to_window
    public :: win_coua$, win_coua
    public :: win_getchar$, win_getchar
    public :: win_getline$, win_getline
    public :: get_wkey$, get_wkey
    public :: get_wkey1$, get_wkey1
    public :: feed_wkeyboard$, feed_wkeyboard
    public :: wkey_waiting$, wkey_waiting
    public :: add_menu_item$, add_menu_item
    public :: remove_menu_item$, remove_menu_item
    public :: replace_enhanced_menu$, replace_enhanced_menu
    public :: replace_enhanced_popup_menu$, replace_enhanced_popup_menu
    public :: display_popup_menu$, display_popup_menu
    public :: set_status_text$, set_status_text
    public :: add_accelerator$, add_accelerator
    public :: remove_accelerator$, remove_accelerator
    public :: add_cursor_monitor$, add_cursor_monitor
    public :: remove_cursor_monitor$, remove_cursor_monitor
    public :: add_focus_monitor$, add_focus_monitor
    public :: remove_focus_monitor$, remove_focus_monitor
    public :: add_keyboard_monitor$, add_keyboard_monitor
    public :: remove_keyboard_monitor$, remove_keyboard_monitor
    public :: set_cursor_waiting$, set_cursor_waiting
    public :: set_mouse_cursor_position$, set_mouse_cursor_position
    public :: set_tooltip_text$, set_tooltip_text
    public :: set_tab_tooltip$, set_tab_tooltip
    public :: current_tab$, current_tab
    public :: new_tab$, new_tab
    public :: delete_tab$, delete_tab
    public :: see_propertysheet_page$, see_propertysheet_page
    public :: see_treeview_selection$, see_treeview_selection
    public :: add_hypertext$, add_hypertext
    public :: change_hypertext$, change_hypertext
    public :: change_help_text$, change_help_text
    public :: auto_scale_font$, auto_scale_font
    public :: bold_font$, bold_font
    public :: italic_font$, italic_font
    public :: underline_font$, underline_font
    public :: rotate_font$, rotate_font
    public :: scale_font$, scale_font
    public :: select_font$, select_font
    public :: select_font_id$, select_font_id
    public :: get_font_id$, get_font_id
    public :: get_font_name$, get_font_name
    public :: getfontsize$, getfontsize
    public :: font_metrics$, font_metrics
    public :: get_system_font$, get_system_font
    public :: get_text_height$, get_text_height
    public :: get_text_size$, get_text_size
    public :: gettextsize$, gettextsize
    public :: set_default_font$, set_default_font
    public :: set_default_proportional_font$, set_default_proportional_font
    public :: set_default_to_fixed_font$, set_default_to_fixed_font
    public :: size_in_pixels$, size_in_pixels
    public :: size_in_points$, size_in_points
    public :: clear_screen$, clear_screen
    public :: clear_bitmap$, clear_bitmap
    public :: draw_line_between$, draw_line_between
    public :: draw_rectangle$, draw_rectangle
    public :: draw_filled_rectangle$, draw_filled_rectangle
    public :: draw_ellipse$, draw_ellipse
    public :: draw_filled_ellipse$, draw_filled_ellipse
    public :: draw_polyline$, draw_polyline
    public :: draw_filled_polygon$, draw_filled_polygon
    public :: draw_bezier$, draw_bezier
    public :: draw_filled_beziersd$, draw_filled_beziersd
    public :: draw_characters$, draw_characters
    public :: draw_point$, draw_point
    public :: get_point$, get_point
    public :: get_rgb_value$, get_rgb_value
    public :: fill_surface$, fill_surface
    public :: fill_to_border$, fill_to_border
    public :: set_line_width$, set_line_width
    public :: set_line_style$, set_line_style
    public :: set_dash_array$, set_dash_array
    public :: set_miter_limit$, set_miter_limit
    public :: set_smoothing_mode$, set_smoothing_mode
    public :: set_opacity$, set_opacity
    public :: graphics_write_mode$, graphics_write_mode
    public :: scroll_graphics$, scroll_graphics
    public :: set_update_rectangle$, set_update_rectangle
    public :: perform_graphics_update$, perform_graphics_update
    public :: set_graphics_selection$, set_graphics_selection
    public :: get_graphics_selected_area$, get_graphics_selected_area
    public :: get_graphical_resolution$, get_graphical_resolution
    public :: get_mouse_info$, get_mouse_info
    public :: get_matched_colour$, get_matched_colour
    public :: get_nearest_screen_colour$, get_nearest_screen_colour
    public :: use_approximate_colours$, use_approximate_colours
    public :: use_rgb_colours$, use_rgb_colours
    public :: set_rgb_colours_default$, set_rgb_colours_default
    public :: high_colour_mode$, high_colour_mode
    public :: create_graphics_region$, create_graphics_region
    public :: new_graphics_region$, new_graphics_region
    public :: delete_graphics_region$, delete_graphics_region
    public :: select_graphics_region$, select_graphics_region
    public :: select_graphics_object$, select_graphics_object
    public :: get_current_graphics_region$, get_current_graphics_region
    public :: copy_graphics_region$, copy_graphics_region
    public :: graphics_to_clipboard$, graphics_to_clipboard
    public :: add_graphics_icon$, add_graphics_icon
    public :: remove_graphics_icon$, remove_graphics_icon
    public :: import_bmp$, import_bmp
    public :: export_bmp$, export_bmp
    public :: write_graphics_to_bmp$, write_graphics_to_bmp
    public :: import_gif$, import_gif
    public :: export_gif$, export_gif
    public :: export_pcx$, export_pcx
    public :: write_graphics_to_pcx$, write_graphics_to_pcx
    public :: import_image$, import_image
    public :: import_file_image$, import_file_image
    public :: import_tex_object$, import_tex_object
    public :: get_im_info$, get_im_info
    public :: create_bitmap$, create_bitmap
    public :: make_bitmap$, make_bitmap
    public :: make_icon$, make_icon
    public :: create_cursor$, create_cursor
    public :: activate_bitmap_palette$, activate_bitmap_palette
    public :: attach_bitmap_palette$, attach_bitmap_palette
    public :: winop_int$, winop_int
    public :: winop_flt$, winop_flt
    public :: winop_clr$, winop_clr
    public :: winop_str$, winop_str
    public :: winop_fun$, winop_fun
    public :: change_plot_int$, change_plot_int
    public :: change_plot_dbl$, change_plot_dbl
    public :: change_plot_chr$, change_plot_chr
    public :: get_plot_point$, get_plot_point
    public :: get_plot_data$, get_plot_data
    public :: plot_redraw$, plot_redraw
    public :: simpleplot_redraw$, simpleplot_redraw
    public :: advance_edit_buffer$, advance_edit_buffer
    public :: scroll_edit_buffer$, scroll_edit_buffer
    public :: set_edit_first_line$, set_edit_first_line
    public :: edit_window_top_left$, edit_window_top_left
    public :: edit_move_end$, edit_move_end
    public :: edit_move_home$, edit_move_home
    public :: edit_move_bof$, edit_move_bof
    public :: edit_move_tof$, edit_move_tof
    public :: edit_delete_lines$, edit_delete_lines
    public :: edit_clipboard_copy$, edit_clipboard_copy
    public :: edit_clipboard_cut$, edit_clipboard_cut
    public :: edit_clipboard_paste$, edit_clipboard_paste
    public :: edit_open_line_mark$, edit_open_line_mark
    public :: edit_open_block_mark$, edit_open_block_mark
    public :: edit_close_mark$, edit_close_mark
    public :: edit_refresh$, edit_refresh
    public :: editfilecloseprompt$, editfilecloseprompt
    public :: editfilemodified$, editfilemodified
    public :: editfilesave$, editfilesave
    public :: editfilesaveas$, editfilesaveas
    public :: getedittext$, getedittext
    public :: open_edit_file$, open_edit_file
    public :: insert_edit_string$, insert_edit_string
    public :: find_edit_string$, find_edit_string
    public :: find_replace_edit_string$, find_replace_edit_string
    public :: next_edit_operation$, next_edit_operation
    public :: undo_edit_change$, undo_edit_change
    public :: choose_colour$, choose_colour
    public :: choose_colour_ex$, choose_colour_ex
    public :: choose_font$, choose_font
    public :: get_filtered_file$, get_filtered_file
    public :: get_multiple_filenames$, get_multiple_filenames
    public :: browse_for_folder1$, browse_for_folder1
    public :: find_file$, find_file
    public :: set_open_dialog_path$, set_open_dialog_path
    public :: copy_to_clipboard$, copy_to_clipboard
    public :: copy_to_clipboard64$, copy_to_clipboard64
    public :: copy_from_clipboard$, copy_from_clipboard
    public :: copy_from_clipboard64$, copy_from_clipboard64
    public :: sizeof_clipboard_text$, sizeof_clipboard_text
    public :: sizeof_clipboard_text64$, sizeof_clipboard_text64
    public :: sizeof_clipboard_bitmap$, sizeof_clipboard_bitmap
    public :: clipboard_to_screen_block$, clipboard_to_screen_block
    public :: set_timer$, set_timer
    public :: kill_timer$, kill_timer
    public :: change_timer_interval$, change_timer_interval
    public :: play_sound$, play_sound
    public :: sound_playing$, sound_playing
    public :: sound_sample_rate$, sound_sample_rate
    public :: set_sound_sample_rate$, set_sound_sample_rate
    public :: open_wav_file_read$, open_wav_file_read
    public :: open_wav_file_write$, open_wav_file_write
    public :: close_wav_file$, close_wav_file
    public :: wav_file_read$, wav_file_read
    public :: wav_file_write$, wav_file_write
    public :: write_wav_file$, write_wav_file
    public :: open_printer$, open_printer
    public :: open_printer1$, open_printer1
    public :: open_printer_to_file$, open_printer_to_file
    public :: open_printer1_to_file$, open_printer1_to_file
    public :: close_printer$, close_printer
    public :: close_printer_only$, close_printer_only
    public :: new_page$, new_page
    public :: do_copies$, do_copies
    public :: print_graphics$, print_graphics
    public :: print_graphics_page$, print_graphics_page
    public :: select_printer$, select_printer
    public :: get_printer_orientation$, get_printer_orientation
    public :: set_printer_orientation$, set_printer_orientation
    public :: printer_dialog_options$, printer_dialog_options
    public :: open_metafile$, open_metafile
    public :: close_metafile$, close_metafile
    public :: open_svg$, open_svg
    public :: open_svg1$, open_svg1
    public :: close_svg$, close_svg

    interface
        integer(c_int32_t) function c_ofui_cfi_winio(fmt, &
            a01, a02, a03, a04, a05, a06, a07, a08, &
            a09, a10, a11, a12, a13, a14, a15, a16, &
            a17, a18, a19, a20, a21, a22, a23, a24, &
            a25, a26, a27, a28, a29, a30, a31, a32, &
            a33, a34, a35, a36, a37, a38, a39, a40, &
            a41, a42, a43, a44, a45, a46, a47, a48, &
            a49, a50, a51, a52, a53, a54, a55, a56, &
            a57, a58, a59, a60, a61, a62, a63, a64) bind(c, name='ofui_cfi_winio')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: fmt
            type(*), dimension(..), optional :: &
                a01, a02, a03, a04, a05, a06, a07, a08, &
                a09, a10, a11, a12, a13, a14, a15, a16, &
                a17, a18, a19, a20, a21, a22, a23, a24, &
                a25, a26, a27, a28, a29, a30, a31, a32, &
                a33, a34, a35, a36, a37, a38, a39, a40, &
                a41, a42, a43, a44, a45, a46, a47, a48, &
                a49, a50, a51, a52, a53, a54, a55, a56, &
                a57, a58, a59, a60, a61, a62, a63, a64
        end function c_ofui_cfi_winio

        subroutine c_ofui_cfi_winop(fmt, &
            a01, a02, a03, a04, a05, a06, a07, a08, &
            a09, a10, a11, a12, a13, a14, a15, a16, &
            a17, a18, a19, a20, a21, a22, a23, a24, &
            a25, a26, a27, a28, a29, a30, a31, a32, &
            a33, a34, a35, a36, a37, a38, a39, a40, &
            a41, a42, a43, a44, a45, a46, a47, a48, &
            a49, a50, a51, a52, a53, a54, a55, a56, &
            a57, a58, a59, a60, a61, a62, a63, a64) bind(c, name='ofui_cfi_winop')
            import c_char
            character(len=*, kind=c_char), intent(in) :: fmt
            type(*), dimension(..), optional :: &
                a01, a02, a03, a04, a05, a06, a07, a08, &
                a09, a10, a11, a12, a13, a14, a15, a16, &
                a17, a18, a19, a20, a21, a22, a23, a24, &
                a25, a26, a27, a28, a29, a30, a31, a32, &
                a33, a34, a35, a36, a37, a38, a39, a40, &
                a41, a42, a43, a44, a45, a46, a47, a48, &
                a49, a50, a51, a52, a53, a54, a55, a56, &
                a57, a58, a59, a60, a61, a62, a63, a64
        end subroutine c_ofui_cfi_winop

        subroutine window_update$(target) bind(c, name='ofui_cfi_window_update')
            type(*), dimension(..), optional :: target
        end subroutine window_update$

        subroutine window_update(target) bind(c, name='ofui_cfi_window_update')
            type(*), dimension(..), optional :: target
        end subroutine window_update

        integer(c_int64_t) function clearwin_info$(key) bind(c, name='ofui_cfi_clearwin_info')
            import c_int64_t, c_char
            character(len=*, kind=c_char), intent(in) :: key
        end function clearwin_info$

        integer(c_int64_t) function clearwin_info(key) bind(c, name='ofui_cfi_clearwin_info')
            import c_int64_t, c_char
            character(len=*, kind=c_char), intent(in) :: key
        end function clearwin_info

        integer(c_int32_t) function c_ofui_cfi_clearwin_string_buf(key, out_buf) &
            bind(c, name='ofui_cfi_clearwin_string_buf')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key
            character(kind=c_char), intent(out) :: out_buf(*)
        end function c_ofui_cfi_clearwin_string_buf

        real(c_double) function clearwin_float$(key) bind(c, name='ofui_cfi_clearwin_float')
            import c_double, c_char
            character(len=*, kind=c_char), intent(in) :: key
        end function clearwin_float$

        real(c_double) function clearwin_float(key) bind(c, name='ofui_cfi_clearwin_float')
            import c_double, c_char
            character(len=*, kind=c_char), intent(in) :: key
        end function clearwin_float

        subroutine set_clearwin_info$(key, val) bind(c, name='ofui_cfi_set_clearwin_info')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key
            integer(c_int32_t), value :: val
        end subroutine set_clearwin_info$

        subroutine set_clearwin_info(key, val) bind(c, name='ofui_cfi_set_clearwin_info')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key
            integer(c_int32_t), value :: val
        end subroutine set_clearwin_info

        subroutine set_clearwin_string$(key, val) bind(c, name='ofui_cfi_set_clearwin_string')
            import c_char
            character(len=*, kind=c_char), intent(in) :: key, val
        end subroutine set_clearwin_string$

        subroutine set_clearwin_string(key, val) bind(c, name='ofui_cfi_set_clearwin_string')
            import c_char
            character(len=*, kind=c_char), intent(in) :: key, val
        end subroutine set_clearwin_string

        subroutine set_clearwin_float$(key, val) bind(c, name='ofui_cfi_set_clearwin_float')
            import c_double, c_char
            character(len=*, kind=c_char), intent(in) :: key
            real(c_double), value :: val
        end subroutine set_clearwin_float$

        subroutine set_clearwin_float(key, val) bind(c, name='ofui_cfi_set_clearwin_float')
            import c_double, c_char
            character(len=*, kind=c_char), intent(in) :: key
            real(c_double), value :: val
        end subroutine set_clearwin_float
        subroutine abort$() bind(c, name='ofui_cw_abort')
        end subroutine abort$
        subroutine cw_abort() bind(c, name='ofui_cw_abort')
        end subroutine cw_abort
        subroutine pause$() bind(c, name='ofui_cw_pause')
        end subroutine pause$
        subroutine cw_pause() bind(c, name='ofui_cw_pause')
        end subroutine cw_pause
        subroutine stop$() bind(c, name='ofui_cw_stop')
        end subroutine stop$
        subroutine cw_stop() bind(c, name='ofui_cw_stop')
        end subroutine cw_stop
        subroutine stop_when_windows_close$() bind(c, name='ofui_cw_stop_when_windows_close')
        end subroutine stop_when_windows_close$
        subroutine stop_when_windows_close() bind(c, name='ofui_cw_stop_when_windows_close')
        end subroutine stop_when_windows_close
        subroutine permit_another_callback$() bind(c, name='ofui_cw_permit_another_callback')
        end subroutine permit_another_callback$
        subroutine permit_another_callback() bind(c, name='ofui_cw_permit_another_callback')
        end subroutine permit_another_callback
        subroutine permit_callback_in_window$(hwnd) bind(c, name='ofui_cw_permit_callback_in_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine permit_callback_in_window$
        subroutine permit_callback_in_window(hwnd) bind(c, name='ofui_cw_permit_callback_in_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine permit_callback_in_window
        subroutine temporary_yield$() bind(c, name='ofui_cw_temporary_yield')
        end subroutine temporary_yield$
        subroutine temporary_yield() bind(c, name='ofui_cw_temporary_yield')
        end subroutine temporary_yield
        subroutine yield_program_control$(opt) bind(c, name='ofui_cw_yield_program_control')
            import c_int32_t
            integer(c_int32_t), value :: opt
        end subroutine yield_program_control$
        subroutine yield_program_control(opt) bind(c, name='ofui_cw_yield_program_control')
            import c_int32_t
            integer(c_int32_t), value :: opt
        end subroutine yield_program_control
        subroutine do_command$(cmd_id) bind(c, name='ofui_cw_do_command')
            import c_int32_t
            integer(c_int32_t), value :: cmd_id
        end subroutine do_command$
        subroutine do_command(cmd_id) bind(c, name='ofui_cw_do_command')
            import c_int32_t
            integer(c_int32_t), value :: cmd_id
        end subroutine do_command
        integer(c_int32_t) function clearwin_version$() bind(c, name='ofui_cw_clearwin_version')
            import c_int32_t
        end function clearwin_version$
        integer(c_int32_t) function clearwin_version() bind(c, name='ofui_cw_clearwin_version')
            import c_int32_t
        end function clearwin_version
        subroutine clearwin_option$(opt) bind(c, name='ofui_cw_clearwin_option')
            import c_char
            character(len=*, kind=c_char), intent(in) :: opt
        end subroutine clearwin_option$
        subroutine clearwin_option(opt) bind(c, name='ofui_cw_clearwin_option')
            import c_char
            character(len=*, kind=c_char), intent(in) :: opt
        end subroutine clearwin_option
        integer(c_int32_t) function set_clearwin_style$(newstyle) bind(c, name='ofui_cw_set_clearwin_style')
            import c_int32_t
            integer(c_int32_t), value :: newstyle
        end function set_clearwin_style$
        integer(c_int32_t) function set_clearwin_style(newstyle) bind(c, name='ofui_cw_set_clearwin_style')
            import c_int32_t
            integer(c_int32_t), value :: newstyle
        end function set_clearwin_style
        subroutine winstyle$(fmt) bind(c, name='ofui_cw_winstyle')
            import c_char
            character(len=*, kind=c_char), intent(in) :: fmt
        end subroutine winstyle$
        subroutine winstyle(fmt) bind(c, name='ofui_cw_winstyle')
            import c_char
            character(len=*, kind=c_char), intent(in) :: fmt
        end subroutine winstyle
        integer(c_int32_t) function start_process$(cmd, params) bind(c, name='ofui_cw_start_process')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: cmd
            character(len=*, kind=c_char), intent(in) :: params
        end function start_process$
        integer(c_int32_t) function start_process(cmd, params) bind(c, name='ofui_cw_start_process')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: cmd
            character(len=*, kind=c_char), intent(in) :: params
        end function start_process
        integer(c_int8_t) function hibyte$(w) bind(c, name='ofui_cw_hibyte')
            import c_int16_t, c_int8_t
            integer(c_int16_t), value :: w
        end function hibyte$
        integer(c_int8_t) function hibyte(w) bind(c, name='ofui_cw_hibyte')
            import c_int16_t, c_int8_t
            integer(c_int16_t), value :: w
        end function hibyte
        integer(c_int8_t) function lobyte$(w) bind(c, name='ofui_cw_lobyte')
            import c_int16_t, c_int8_t
            integer(c_int16_t), value :: w
        end function lobyte$
        integer(c_int8_t) function lobyte(w) bind(c, name='ofui_cw_lobyte')
            import c_int16_t, c_int8_t
            integer(c_int16_t), value :: w
        end function lobyte
        integer(c_int16_t) function hiword$(dw) bind(c, name='ofui_cw_hiword')
            import c_int16_t, c_int32_t
            integer(c_int32_t), value :: dw
        end function hiword$
        integer(c_int16_t) function hiword(dw) bind(c, name='ofui_cw_hiword')
            import c_int16_t, c_int32_t
            integer(c_int32_t), value :: dw
        end function hiword
        integer(c_int16_t) function loword$(dw) bind(c, name='ofui_cw_loword')
            import c_int16_t, c_int32_t
            integer(c_int32_t), value :: dw
        end function loword$
        integer(c_int16_t) function loword(dw) bind(c, name='ofui_cw_loword')
            import c_int16_t, c_int32_t
            integer(c_int32_t), value :: dw
        end function loword
        integer(c_int32_t) function c_ofui_cw_invalid_float(val) bind(c, name='ofui_cw_invalid_float')
            import c_float, c_int32_t
            real(c_float), value :: val
        end function c_ofui_cw_invalid_float
        integer(c_int32_t) function c_ofui_cw_invalid_double(val) bind(c, name='ofui_cw_invalid_double')
            import c_double, c_int32_t
            real(c_double), value :: val
        end function c_ofui_cw_invalid_double
        integer(c_int32_t) function rgb$(r, g, b) bind(c, name='ofui_cw_rgb')
            import c_int32_t
            integer(c_int32_t), value :: r
            integer(c_int32_t), value :: g
            integer(c_int32_t), value :: b
        end function rgb$
        integer(c_int32_t) function rgb(r, g, b) bind(c, name='ofui_cw_rgb')
            import c_int32_t
            integer(c_int32_t), value :: r
            integer(c_int32_t), value :: g
            integer(c_int32_t), value :: b
        end function rgb
        integer(c_int32_t) function nargb$(a, r, g, b) bind(c, name='ofui_cw_nargb')
            import c_int32_t
            integer(c_int32_t), value :: a
            integer(c_int32_t), value :: r
            integer(c_int32_t), value :: g
            integer(c_int32_t), value :: b
        end function nargb$
        integer(c_int32_t) function nargb(a, r, g, b) bind(c, name='ofui_cw_nargb')
            import c_int32_t
            integer(c_int32_t), value :: a
            integer(c_int32_t), value :: r
            integer(c_int32_t), value :: g
            integer(c_int32_t), value :: b
        end function nargb
        integer(c_int64_t) function create_window$(title, x, y, xw, yw) bind(c, name='ofui_cw_create_window')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: title
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
            integer(c_int32_t), value :: xw
            integer(c_int32_t), value :: yw
        end function create_window$
        integer(c_int64_t) function create_window(title, x, y, xw, yw) bind(c, name='ofui_cw_create_window')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: title
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
            integer(c_int32_t), value :: xw
            integer(c_int32_t), value :: yw
        end function create_window
        subroutine destroy_window$(hwnd) bind(c, name='ofui_cw_destroy_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine destroy_window$
        subroutine destroy_window(hwnd) bind(c, name='ofui_cw_destroy_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine destroy_window
        subroutine update_window$(w) bind(c, name='ofui_cw_update_window')
            import c_int64_t
            integer(c_int64_t), value :: w
        end subroutine update_window$
        subroutine update_window(w) bind(c, name='ofui_cw_update_window')
            import c_int64_t
            integer(c_int64_t), value :: w
        end subroutine update_window
        subroutine clear_window$(hwnd) bind(c, name='ofui_cw_clear_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine clear_window$
        subroutine clear_window(hwnd) bind(c, name='ofui_cw_clear_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine clear_window
        subroutine move_window$(hwnd, x, y) bind(c, name='ofui_cw_move_window')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end subroutine move_window$
        subroutine move_window(hwnd, x, y) bind(c, name='ofui_cw_move_window')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end subroutine move_window
        subroutine resize_window$(hwnd, w, h) bind(c, name='ofui_cw_resize_window')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
        end subroutine resize_window$
        subroutine resize_window(hwnd, w, h) bind(c, name='ofui_cw_resize_window')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
        end subroutine resize_window
        subroutine get_window_location$(hwnd, x, y, w, h) bind(c, name='ofui_cw_get_window_location')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), intent(inout) :: x
            integer(c_int32_t), intent(inout) :: y
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end subroutine get_window_location$
        subroutine get_window_location(hwnd, x, y, w, h) bind(c, name='ofui_cw_get_window_location')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), intent(inout) :: x
            integer(c_int32_t), intent(inout) :: y
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end subroutine get_window_location
        integer(c_int64_t) function get_default_window$() bind(c, name='ofui_cw_get_default_window')
            import c_int64_t
        end function get_default_window$
        integer(c_int64_t) function get_default_window() bind(c, name='ofui_cw_get_default_window')
            import c_int64_t
        end function get_default_window
        integer(c_int64_t) function set_default_window$(hwnd) bind(c, name='ofui_cw_set_default_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end function set_default_window$
        integer(c_int64_t) function set_default_window(hwnd) bind(c, name='ofui_cw_set_default_window')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end function set_default_window
        integer(c_int32_t) function get_clearwin_text$(hwd, buf, copy) bind(c, name='ofui_cw_get_clearwin_text')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwd
            character(len=*, kind=c_char), intent(inout) :: buf
            integer(c_int32_t), value :: copy
        end function get_clearwin_text$
        integer(c_int32_t) function get_clearwin_text(hwd, buf, copy) bind(c, name='ofui_cw_get_clearwin_text')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwd
            character(len=*, kind=c_char), intent(inout) :: buf
            integer(c_int32_t), value :: copy
        end function get_clearwin_text
        subroutine set_max_dialog_size$(w, h) bind(c, name='ofui_cw_set_max_dialog_size')
            import c_int32_t
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
        end subroutine set_max_dialog_size$
        subroutine set_max_dialog_size(w, h) bind(c, name='ofui_cw_set_max_dialog_size')
            import c_int32_t
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
        end subroutine set_max_dialog_size
        subroutine set_max_lines$(hwnd, n) bind(c, name='ofui_cw_set_max_lines')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: n
        end subroutine set_max_lines$
        subroutine set_max_lines(hwnd, n) bind(c, name='ofui_cw_set_max_lines')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: n
        end subroutine set_max_lines
        subroutine set_all_max_lines$(n) bind(c, name='ofui_cw_set_all_max_lines')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine set_all_max_lines$
        subroutine set_all_max_lines(n) bind(c, name='ofui_cw_set_all_max_lines')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine set_all_max_lines
        subroutine set_control_back_colour$(hwnd, col) bind(c, name='ofui_cw_set_control_back_colour')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: col
        end subroutine set_control_back_colour$
        subroutine set_control_back_colour(hwnd, col) bind(c, name='ofui_cw_set_control_back_colour')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: col
        end subroutine set_control_back_colour
        subroutine set_control_text_colour$(hwnd, col) bind(c, name='ofui_cw_set_control_text_colour')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: col
        end subroutine set_control_text_colour$
        subroutine set_control_text_colour(hwnd, col) bind(c, name='ofui_cw_set_control_text_colour')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: col
        end subroutine set_control_text_colour
        subroutine set_control_visibility$(hwnd, show) bind(c, name='ofui_cw_set_control_visibility')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: show
        end subroutine set_control_visibility$
        subroutine set_control_visibility(hwnd, show) bind(c, name='ofui_cw_set_control_visibility')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: show
        end subroutine set_control_visibility
        subroutine set_float_limits$(hwnd, mn, mx) bind(c, name='ofui_cw_set_float_limits')
            import c_double, c_int64_t
            integer(c_int64_t), value :: hwnd
            real(c_double), value :: mn
            real(c_double), value :: mx
        end subroutine set_float_limits$
        subroutine set_float_limits(hwnd, mn, mx) bind(c, name='ofui_cw_set_float_limits')
            import c_double, c_int64_t
            integer(c_int64_t), value :: hwnd
            real(c_double), value :: mn
            real(c_double), value :: mx
        end subroutine set_float_limits
        subroutine set_integer_limits$(hwnd, mn, mx) bind(c, name='ofui_cw_set_integer_limits')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: mn
            integer(c_int32_t), value :: mx
        end subroutine set_integer_limits$
        subroutine set_integer_limits(hwnd, mn, mx) bind(c, name='ofui_cw_set_integer_limits')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: mn
            integer(c_int32_t), value :: mx
        end subroutine set_integer_limits
        subroutine set_highlighted$(hwnd) bind(c, name='ofui_cw_set_highlighted')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine set_highlighted$
        subroutine set_highlighted(hwnd) bind(c, name='ofui_cw_set_highlighted')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine set_highlighted
        subroutine set_increment$(hwnd, step) bind(c, name='ofui_cw_set_increment')
            import c_double, c_int64_t
            integer(c_int64_t), value :: hwnd
            real(c_double), value :: step
        end subroutine set_increment$
        subroutine set_increment(hwnd, step) bind(c, name='ofui_cw_set_increment')
            import c_double, c_int64_t
            integer(c_int64_t), value :: hwnd
            real(c_double), value :: step
        end subroutine set_increment
        subroutine unblank_control$(hwnd) bind(c, name='ofui_cw_unblank_control')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine unblank_control$
        subroutine unblank_control(hwnd) bind(c, name='ofui_cw_unblank_control')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine unblank_control
        subroutine set_user_data$(hwnd, locdata) bind(c, name='ofui_cw_set_user_data')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int64_t), value :: locdata
        end subroutine set_user_data$
        subroutine set_user_data(hwnd, locdata) bind(c, name='ofui_cw_set_user_data')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int64_t), value :: locdata
        end subroutine set_user_data
        integer(c_int64_t) function get_user_data$(hwnd) bind(c, name='ofui_cw_get_user_data')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end function get_user_data$
        integer(c_int64_t) function get_user_data(hwnd) bind(c, name='ofui_cw_get_user_data')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end function get_user_data
        subroutine unfreeze_window_contents$(hwnd) bind(c, name='ofui_cw_unfreeze_window_contents')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine unfreeze_window_contents$
        subroutine unfreeze_window_contents(hwnd) bind(c, name='ofui_cw_unfreeze_window_contents')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine unfreeze_window_contents
        subroutine progress_bar$(x) bind(c, name='ofui_cw_progress_bar')
            import c_float
            real(c_float), value :: x
        end subroutine progress_bar$
        subroutine progress_bar(x) bind(c, name='ofui_cw_progress_bar')
            import c_float
            real(c_float), value :: x
        end subroutine progress_bar
        subroutine adjust_ib_sizes$(hwnd) bind(c, name='ofui_cw_adjust_ib_sizes')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine adjust_ib_sizes$
        subroutine adjust_ib_sizes(hwnd) bind(c, name='ofui_cw_adjust_ib_sizes')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine adjust_ib_sizes
        subroutine open_to_window$(unit, hwnd) bind(c, name='ofui_cw_open_to_window')
            import c_int32_t, c_int64_t
            integer(c_int32_t), value :: unit
            integer(c_int64_t), value :: hwnd
        end subroutine open_to_window$
        subroutine open_to_window(unit, hwnd) bind(c, name='ofui_cw_open_to_window')
            import c_int32_t, c_int64_t
            integer(c_int32_t), value :: unit
            integer(c_int64_t), value :: hwnd
        end subroutine open_to_window
        subroutine win_coua$(hwnd, str, n) bind(c, name='ofui_cw_win_coua')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: str
            integer(c_int32_t), value :: n
        end subroutine win_coua$
        subroutine win_coua(hwnd, str, n) bind(c, name='ofui_cw_win_coua')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: str
            integer(c_int32_t), value :: n
        end subroutine win_coua
        integer(c_int32_t) function win_getchar$(hwnd) bind(c, name='ofui_cw_win_getchar')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function win_getchar$
        integer(c_int32_t) function win_getchar(hwnd) bind(c, name='ofui_cw_win_getchar')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function win_getchar
        subroutine win_getline$(hwnd, line) bind(c, name='ofui_cw_win_getline')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(inout) :: line
        end subroutine win_getline$
        subroutine win_getline(hwnd, line) bind(c, name='ofui_cw_win_getline')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(inout) :: line
        end subroutine win_getline
        integer(c_int32_t) function get_wkey$() bind(c, name='ofui_cw_get_wkey')
            import c_int32_t
        end function get_wkey$
        integer(c_int32_t) function get_wkey() bind(c, name='ofui_cw_get_wkey')
            import c_int32_t
        end function get_wkey
        integer(c_int32_t) function get_wkey1$() bind(c, name='ofui_cw_get_wkey1')
            import c_int32_t
        end function get_wkey1$
        integer(c_int32_t) function get_wkey1() bind(c, name='ofui_cw_get_wkey1')
            import c_int32_t
        end function get_wkey1
        subroutine feed_wkeyboard$(key, err) bind(c, name='ofui_cw_feed_wkeyboard')
            import c_int32_t
            integer(c_int32_t), value :: key
            integer(c_int32_t), intent(inout) :: err
        end subroutine feed_wkeyboard$
        subroutine feed_wkeyboard(key, err) bind(c, name='ofui_cw_feed_wkeyboard')
            import c_int32_t
            integer(c_int32_t), value :: key
            integer(c_int32_t), intent(inout) :: err
        end subroutine feed_wkeyboard
        integer(c_int32_t) function wkey_waiting$() bind(c, name='ofui_cw_wkey_waiting')
            import c_int32_t
        end function wkey_waiting$
        integer(c_int32_t) function wkey_waiting() bind(c, name='ofui_cw_wkey_waiting')
            import c_int32_t
        end function wkey_waiting
        subroutine c_ofui_cw_add_menu_item(hwnd, name, enable, check, cb) bind(c, name='ofui_cw_add_menu_item')
            import c_char, c_int32_t, c_int64_t, cw_cb_noarg_i
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: name
            integer(c_int32_t), value :: enable
            integer(c_int32_t), value :: check
            procedure(cw_cb_noarg_i) :: cb
        end subroutine c_ofui_cw_add_menu_item
        subroutine remove_menu_item$(hwnd) bind(c, name='ofui_cw_remove_menu_item')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine remove_menu_item$
        subroutine remove_menu_item(hwnd) bind(c, name='ofui_cw_remove_menu_item')
            import c_int64_t
            integer(c_int64_t), value :: hwnd
        end subroutine remove_menu_item
        subroutine replace_enhanced_menu$(hwnd, menu) bind(c, name='ofui_cw_replace_enhanced_menu')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: menu
        end subroutine replace_enhanced_menu$
        subroutine replace_enhanced_menu(hwnd, menu) bind(c, name='ofui_cw_replace_enhanced_menu')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: menu
        end subroutine replace_enhanced_menu
        subroutine replace_enhanced_popup_menu$(hwnd, menu) bind(c, name='ofui_cw_replace_enhanced_popup_menu')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: menu
        end subroutine replace_enhanced_popup_menu$
        subroutine replace_enhanced_popup_menu(hwnd, menu) bind(c, name='ofui_cw_replace_enhanced_popup_menu')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: menu
        end subroutine replace_enhanced_popup_menu
        subroutine display_popup_menu$() bind(c, name='ofui_cw_display_popup_menu')
        end subroutine display_popup_menu$
        subroutine display_popup_menu() bind(c, name='ofui_cw_display_popup_menu')
        end subroutine display_popup_menu
        subroutine set_status_text$(hwnd, panel, text) bind(c, name='ofui_cw_set_status_text')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: panel
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_status_text$
        subroutine set_status_text(hwnd, panel, text) bind(c, name='ofui_cw_set_status_text')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: panel
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_status_text
        subroutine c_ofui_cw_add_accelerator(hwnd, key, cb) bind(c, name='ofui_cw_add_accelerator')
            import c_char, c_int64_t, cw_cb_noarg_i
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: key
            procedure(cw_cb_noarg_i) :: cb
        end subroutine c_ofui_cw_add_accelerator
        subroutine remove_accelerator$(hwnd, key) bind(c, name='ofui_cw_remove_accelerator')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: key
        end subroutine remove_accelerator$
        subroutine remove_accelerator(hwnd, key) bind(c, name='ofui_cw_remove_accelerator')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: key
        end subroutine remove_accelerator
        subroutine c_ofui_cw_add_cursor_monitor(cb) bind(c, name='ofui_cw_add_cursor_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine c_ofui_cw_add_cursor_monitor
        subroutine remove_cursor_monitor$(cb) bind(c, name='ofui_cw_remove_cursor_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine remove_cursor_monitor$
        subroutine remove_cursor_monitor(cb) bind(c, name='ofui_cw_remove_cursor_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine remove_cursor_monitor
        subroutine c_ofui_cw_add_focus_monitor(cb) bind(c, name='ofui_cw_add_focus_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine c_ofui_cw_add_focus_monitor
        subroutine remove_focus_monitor$(cb) bind(c, name='ofui_cw_remove_focus_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine remove_focus_monitor$
        subroutine remove_focus_monitor(cb) bind(c, name='ofui_cw_remove_focus_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine remove_focus_monitor
        subroutine c_ofui_cw_add_keyboard_monitor(cb) bind(c, name='ofui_cw_add_keyboard_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine c_ofui_cw_add_keyboard_monitor
        subroutine remove_keyboard_monitor$(cb) bind(c, name='ofui_cw_remove_keyboard_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine remove_keyboard_monitor$
        subroutine remove_keyboard_monitor(cb) bind(c, name='ofui_cw_remove_keyboard_monitor')
            import cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end subroutine remove_keyboard_monitor
        subroutine set_cursor_waiting$(wait) bind(c, name='ofui_cw_set_cursor_waiting')
            import c_int32_t
            integer(c_int32_t), value :: wait
        end subroutine set_cursor_waiting$
        subroutine set_cursor_waiting(wait) bind(c, name='ofui_cw_set_cursor_waiting')
            import c_int32_t
            integer(c_int32_t), value :: wait
        end subroutine set_cursor_waiting
        subroutine set_mouse_cursor_position$(hwnd, x, y) bind(c, name='ofui_cw_set_mouse_cursor_position')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end subroutine set_mouse_cursor_position$
        subroutine set_mouse_cursor_position(hwnd, x, y) bind(c, name='ofui_cw_set_mouse_cursor_position')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end subroutine set_mouse_cursor_position
        subroutine set_tooltip_text$(hwnd, text) bind(c, name='ofui_cw_set_tooltip_text')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_tooltip_text$
        subroutine set_tooltip_text(hwnd, text) bind(c, name='ofui_cw_set_tooltip_text')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_tooltip_text
        subroutine set_tab_tooltip$(idx, text) bind(c, name='ofui_cw_set_tab_tooltip')
            import c_char, c_int32_t
            integer(c_int32_t), value :: idx
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_tab_tooltip$
        subroutine set_tab_tooltip(idx, text) bind(c, name='ofui_cw_set_tab_tooltip')
            import c_char, c_int32_t
            integer(c_int32_t), value :: idx
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_tab_tooltip
        integer(c_int32_t) function current_tab$() bind(c, name='ofui_cw_current_tab')
            import c_int32_t
        end function current_tab$
        integer(c_int32_t) function current_tab() bind(c, name='ofui_cw_current_tab')
            import c_int32_t
        end function current_tab
        integer(c_int32_t) function new_tab$(idx, caption) bind(c, name='ofui_cw_new_tab')
            import c_char, c_int32_t
            integer(c_int32_t), value :: idx
            character(len=*, kind=c_char), intent(in) :: caption
        end function new_tab$
        integer(c_int32_t) function new_tab(idx, caption) bind(c, name='ofui_cw_new_tab')
            import c_char, c_int32_t
            integer(c_int32_t), value :: idx
            character(len=*, kind=c_char), intent(in) :: caption
        end function new_tab
        subroutine delete_tab$(idx) bind(c, name='ofui_cw_delete_tab')
            import c_int32_t
            integer(c_int32_t), value :: idx
        end subroutine delete_tab$
        subroutine delete_tab(idx) bind(c, name='ofui_cw_delete_tab')
            import c_int32_t
            integer(c_int32_t), value :: idx
        end subroutine delete_tab
        subroutine see_propertysheet_page$(sheet_n) bind(c, name='ofui_cw_see_propertysheet_page')
            import c_int32_t
            integer(c_int32_t), value :: sheet_n
        end subroutine see_propertysheet_page$
        subroutine see_propertysheet_page(sheet_n) bind(c, name='ofui_cw_see_propertysheet_page')
            import c_int32_t
            integer(c_int32_t), value :: sheet_n
        end subroutine see_propertysheet_page
        subroutine see_treeview_selection$(pt) bind(c, name='ofui_cw_see_treeview_selection')
            import c_int32_t
            integer(c_int32_t), value :: pt
        end subroutine see_treeview_selection$
        subroutine see_treeview_selection(pt) bind(c, name='ofui_cw_see_treeview_selection')
            import c_int32_t
            integer(c_int32_t), value :: pt
        end subroutine see_treeview_selection
        subroutine add_hypertext$(buf, sz, name) bind(c, name='ofui_cw_add_hypertext')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: buf
            integer(c_int32_t), value :: sz
            character(len=*, kind=c_char), intent(in) :: name
        end subroutine add_hypertext$
        subroutine add_hypertext(buf, sz, name) bind(c, name='ofui_cw_add_hypertext')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: buf
            integer(c_int32_t), value :: sz
            character(len=*, kind=c_char), intent(in) :: name
        end subroutine add_hypertext
        subroutine change_hypertext$(hwnd, topic) bind(c, name='ofui_cw_change_hypertext')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: topic
        end subroutine change_hypertext$
        subroutine change_hypertext(hwnd, topic) bind(c, name='ofui_cw_change_hypertext')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: topic
        end subroutine change_hypertext
        subroutine change_help_text$(hwnd, text) bind(c, name='ofui_cw_change_help_text')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine change_help_text$
        subroutine change_help_text(hwnd, text) bind(c, name='ofui_cw_change_help_text')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine change_help_text
        subroutine auto_scale_font$() bind(c, name='ofui_cw_auto_scale_font')
        end subroutine auto_scale_font$
        subroutine auto_scale_font() bind(c, name='ofui_cw_auto_scale_font')
        end subroutine auto_scale_font
        subroutine bold_font$(active) bind(c, name='ofui_cw_bold_font')
            import c_int32_t
            integer(c_int32_t), value :: active
        end subroutine bold_font$
        subroutine bold_font(active) bind(c, name='ofui_cw_bold_font')
            import c_int32_t
            integer(c_int32_t), value :: active
        end subroutine bold_font
        subroutine italic_font$(ital) bind(c, name='ofui_cw_italic_font')
            import c_int32_t
            integer(c_int32_t), value :: ital
        end subroutine italic_font$
        subroutine italic_font(ital) bind(c, name='ofui_cw_italic_font')
            import c_int32_t
            integer(c_int32_t), value :: ital
        end subroutine italic_font
        subroutine underline_font$(active) bind(c, name='ofui_cw_underline_font')
            import c_int32_t
            integer(c_int32_t), value :: active
        end subroutine underline_font$
        subroutine underline_font(active) bind(c, name='ofui_cw_underline_font')
            import c_int32_t
            integer(c_int32_t), value :: active
        end subroutine underline_font
        subroutine rotate_font$(rot) bind(c, name='ofui_cw_rotate_font')
            import c_double
            real(c_double), value :: rot
        end subroutine rotate_font$
        subroutine rotate_font(rot) bind(c, name='ofui_cw_rotate_font')
            import c_double
            real(c_double), value :: rot
        end subroutine rotate_font
        subroutine scale_font$(sz) bind(c, name='ofui_cw_scale_font')
            import c_double
            real(c_double), value :: sz
        end subroutine scale_font$
        subroutine scale_font(sz) bind(c, name='ofui_cw_scale_font')
            import c_double
            real(c_double), value :: sz
        end subroutine scale_font
        subroutine select_font$(name) bind(c, name='ofui_cw_select_font')
            import c_char
            character(len=*, kind=c_char), intent(in) :: name
        end subroutine select_font$
        subroutine select_font(name) bind(c, name='ofui_cw_select_font')
            import c_char
            character(len=*, kind=c_char), intent(in) :: name
        end subroutine select_font
        integer(c_int32_t) function select_font_id$(id) bind(c, name='ofui_cw_select_font_id')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: id
        end function select_font_id$
        integer(c_int32_t) function select_font_id(id) bind(c, name='ofui_cw_select_font_id')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: id
        end function select_font_id
        subroutine get_font_id$(id) bind(c, name='ofui_cw_get_font_id')
            import c_int64_t
            integer(c_int64_t), intent(inout) :: id
        end subroutine get_font_id$
        subroutine get_font_id(id) bind(c, name='ofui_cw_get_font_id')
            import c_int64_t
            integer(c_int64_t), intent(inout) :: id
        end subroutine get_font_id
        subroutine get_font_name$(name, num) bind(c, name='ofui_cw_get_font_name')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(inout) :: name
            integer(c_int32_t), value :: num
        end subroutine get_font_name$
        subroutine get_font_name(name, num) bind(c, name='ofui_cw_get_font_name')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(inout) :: name
            integer(c_int32_t), value :: num
        end subroutine get_font_name
        subroutine getfontsize$(hfont, w, h) bind(c, name='ofui_cw_getfontsize')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hfont
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end subroutine getfontsize$
        subroutine getfontsize(hfont, w, h) bind(c, name='ofui_cw_getfontsize')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hfont
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end subroutine getfontsize
        subroutine font_metrics$(metrics) bind(c, name='ofui_cw_font_metrics')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: metrics(*)
        end subroutine font_metrics$
        subroutine font_metrics(metrics) bind(c, name='ofui_cw_font_metrics')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: metrics(*)
        end subroutine font_metrics
        subroutine get_system_font$(h, w, esc, ori, wt, it, ul, name) bind(c, name='ofui_cw_get_system_font')
            import c_char, c_int32_t
            integer(c_int32_t), intent(inout) :: h
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: esc
            integer(c_int32_t), intent(inout) :: ori
            integer(c_int32_t), intent(inout) :: wt
            integer(c_int32_t), intent(inout) :: it
            integer(c_int32_t), intent(inout) :: ul
            character(len=*, kind=c_char), intent(inout) :: name
        end subroutine get_system_font$
        subroutine get_system_font(h, w, esc, ori, wt, it, ul, name) bind(c, name='ofui_cw_get_system_font')
            import c_char, c_int32_t
            integer(c_int32_t), intent(inout) :: h
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: esc
            integer(c_int32_t), intent(inout) :: ori
            integer(c_int32_t), intent(inout) :: wt
            integer(c_int32_t), intent(inout) :: it
            integer(c_int32_t), intent(inout) :: ul
            character(len=*, kind=c_char), intent(inout) :: name
        end subroutine get_system_font
        integer(c_int32_t) function get_text_height$(s) bind(c, name='ofui_cw_get_text_height')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: s
        end function get_text_height$
        integer(c_int32_t) function get_text_height(s) bind(c, name='ofui_cw_get_text_height')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: s
        end function get_text_height
        subroutine get_text_size$(s, w, d) bind(c, name='ofui_cw_get_text_size')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: s
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: d
        end subroutine get_text_size$
        subroutine get_text_size(s, w, d) bind(c, name='ofui_cw_get_text_size')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: s
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: d
        end subroutine get_text_size
        subroutine gettextsize$(hwnd, s, w, d) bind(c, name='ofui_cw_gettextsize')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: s
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: d
        end subroutine gettextsize$
        subroutine gettextsize(hwnd, s, w, d) bind(c, name='ofui_cw_gettextsize')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: s
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: d
        end subroutine gettextsize
        subroutine set_default_font$(hfont) bind(c, name='ofui_cw_set_default_font')
            import c_int64_t
            integer(c_int64_t), value :: hfont
        end subroutine set_default_font$
        subroutine set_default_font(hfont) bind(c, name='ofui_cw_set_default_font')
            import c_int64_t
            integer(c_int64_t), value :: hfont
        end subroutine set_default_font
        subroutine set_default_proportional_font$() bind(c, name='ofui_cw_set_default_proportional_font')
        end subroutine set_default_proportional_font$
        subroutine set_default_proportional_font() bind(c, name='ofui_cw_set_default_proportional_font')
        end subroutine set_default_proportional_font
        subroutine set_default_to_fixed_font$() bind(c, name='ofui_cw_set_default_to_fixed_font')
        end subroutine set_default_to_fixed_font$
        subroutine set_default_to_fixed_font() bind(c, name='ofui_cw_set_default_to_fixed_font')
        end subroutine set_default_to_fixed_font
        subroutine size_in_pixels$(h, w) bind(c, name='ofui_cw_size_in_pixels')
            import c_int32_t
            integer(c_int32_t), value :: h
            integer(c_int32_t), value :: w
        end subroutine size_in_pixels$
        subroutine size_in_pixels(h, w) bind(c, name='ofui_cw_size_in_pixels')
            import c_int32_t
            integer(c_int32_t), value :: h
            integer(c_int32_t), value :: w
        end subroutine size_in_pixels
        subroutine size_in_points$(h, w) bind(c, name='ofui_cw_size_in_points')
            import c_int32_t
            integer(c_int32_t), value :: h
            integer(c_int32_t), value :: w
        end subroutine size_in_points$
        subroutine size_in_points(h, w) bind(c, name='ofui_cw_size_in_points')
            import c_int32_t
            integer(c_int32_t), value :: h
            integer(c_int32_t), value :: w
        end subroutine size_in_points
        subroutine clear_screen$() bind(c, name='ofui_cw_clear_screen')
        end subroutine clear_screen$
        subroutine clear_screen() bind(c, name='ofui_cw_clear_screen')
        end subroutine clear_screen
        subroutine clear_bitmap$(hdc) bind(c, name='ofui_cw_clear_bitmap')
            import c_int64_t
            integer(c_int64_t), value :: hdc
        end subroutine clear_bitmap$
        subroutine clear_bitmap(hdc) bind(c, name='ofui_cw_clear_bitmap')
            import c_int64_t
            integer(c_int64_t), value :: hdc
        end subroutine clear_bitmap
        subroutine draw_line_between$(x1, y1, x2, y2, icol) bind(c, name='ofui_cw_draw_line_between')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
            integer(c_int32_t), value :: icol
        end subroutine draw_line_between$
        subroutine draw_line_between(x1, y1, x2, y2, icol) bind(c, name='ofui_cw_draw_line_between')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
            integer(c_int32_t), value :: icol
        end subroutine draw_line_between
        subroutine draw_rectangle$(x1, y1, x2, y2, icol) bind(c, name='ofui_cw_draw_rectangle')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
            integer(c_int32_t), value :: icol
        end subroutine draw_rectangle$
        subroutine draw_rectangle(x1, y1, x2, y2, icol) bind(c, name='ofui_cw_draw_rectangle')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
            integer(c_int32_t), value :: icol
        end subroutine draw_rectangle
        subroutine draw_filled_rectangle$(x1, y1, x2, y2, icol) bind(c, name='ofui_cw_draw_filled_rectangle')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_rectangle$
        subroutine draw_filled_rectangle(x1, y1, x2, y2, icol) bind(c, name='ofui_cw_draw_filled_rectangle')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_rectangle
        subroutine draw_ellipse$(xc, yc, a, b, icol) bind(c, name='ofui_cw_draw_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: xc
            integer(c_int32_t), value :: yc
            integer(c_int32_t), value :: a
            integer(c_int32_t), value :: b
            integer(c_int32_t), value :: icol
        end subroutine draw_ellipse$
        subroutine draw_ellipse(xc, yc, a, b, icol) bind(c, name='ofui_cw_draw_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: xc
            integer(c_int32_t), value :: yc
            integer(c_int32_t), value :: a
            integer(c_int32_t), value :: b
            integer(c_int32_t), value :: icol
        end subroutine draw_ellipse
        subroutine draw_filled_ellipse$(xc, yc, a, b, icol) bind(c, name='ofui_cw_draw_filled_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: xc
            integer(c_int32_t), value :: yc
            integer(c_int32_t), value :: a
            integer(c_int32_t), value :: b
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_ellipse$
        subroutine draw_filled_ellipse(xc, yc, a, b, icol) bind(c, name='ofui_cw_draw_filled_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: xc
            integer(c_int32_t), value :: yc
            integer(c_int32_t), value :: a
            integer(c_int32_t), value :: b
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_ellipse
        subroutine draw_polyline$(ix, iy, n, icol) bind(c, name='ofui_cw_draw_polyline')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: ix(*)
            integer(c_int32_t), intent(inout) :: iy(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_polyline$
        subroutine draw_polyline(ix, iy, n, icol) bind(c, name='ofui_cw_draw_polyline')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: ix(*)
            integer(c_int32_t), intent(inout) :: iy(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_polyline
        subroutine draw_filled_polygon$(ix, iy, n, icol) bind(c, name='ofui_cw_draw_filled_polygon')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: ix(*)
            integer(c_int32_t), intent(inout) :: iy(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_polygon$
        subroutine draw_filled_polygon(ix, iy, n, icol) bind(c, name='ofui_cw_draw_filled_polygon')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: ix(*)
            integer(c_int32_t), intent(inout) :: iy(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_polygon
        subroutine draw_bezier$(x, y, n, icol) bind(c, name='ofui_cw_draw_bezier')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: x(*)
            integer(c_int32_t), intent(inout) :: y(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_bezier$
        subroutine draw_bezier(x, y, n, icol) bind(c, name='ofui_cw_draw_bezier')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: x(*)
            integer(c_int32_t), intent(inout) :: y(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_bezier
        subroutine draw_filled_beziersd$(x, y, n, icol) bind(c, name='ofui_cw_draw_filled_beziersd')
            import c_double, c_int32_t
            real(c_double), intent(inout) :: x(*)
            real(c_double), intent(inout) :: y(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_beziersd$
        subroutine draw_filled_beziersd(x, y, n, icol) bind(c, name='ofui_cw_draw_filled_beziersd')
            import c_double, c_int32_t
            real(c_double), intent(inout) :: x(*)
            real(c_double), intent(inout) :: y(*)
            integer(c_int32_t), value :: n
            integer(c_int32_t), value :: icol
        end subroutine draw_filled_beziersd
        subroutine draw_characters$(str, ih, iv, icol) bind(c, name='ofui_cw_draw_characters')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: str
            integer(c_int32_t), value :: ih
            integer(c_int32_t), value :: iv
            integer(c_int32_t), value :: icol
        end subroutine draw_characters$
        subroutine draw_characters(str, ih, iv, icol) bind(c, name='ofui_cw_draw_characters')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: str
            integer(c_int32_t), value :: ih
            integer(c_int32_t), value :: iv
            integer(c_int32_t), value :: icol
        end subroutine draw_characters
        subroutine draw_point$(ih, iv, icol) bind(c, name='ofui_cw_draw_point')
            import c_int32_t
            integer(c_int32_t), value :: ih
            integer(c_int32_t), value :: iv
            integer(c_int32_t), value :: icol
        end subroutine draw_point$
        subroutine draw_point(ih, iv, icol) bind(c, name='ofui_cw_draw_point')
            import c_int32_t
            integer(c_int32_t), value :: ih
            integer(c_int32_t), value :: iv
            integer(c_int32_t), value :: icol
        end subroutine draw_point
        subroutine get_point$(ih, iv, icol) bind(c, name='ofui_cw_get_point')
            import c_int32_t
            integer(c_int32_t), value :: ih
            integer(c_int32_t), value :: iv
            integer(c_int32_t), intent(inout) :: icol
        end subroutine get_point$
        subroutine get_point(ih, iv, icol) bind(c, name='ofui_cw_get_point')
            import c_int32_t
            integer(c_int32_t), value :: ih
            integer(c_int32_t), value :: iv
            integer(c_int32_t), intent(inout) :: icol
        end subroutine get_point
        subroutine get_rgb_value$(hor, ver, val) bind(c, name='ofui_cw_get_rgb_value')
            import c_int32_t
            integer(c_int32_t), value :: hor
            integer(c_int32_t), value :: ver
            integer(c_int32_t), intent(inout) :: val
        end subroutine get_rgb_value$
        subroutine get_rgb_value(hor, ver, val) bind(c, name='ofui_cw_get_rgb_value')
            import c_int32_t
            integer(c_int32_t), value :: hor
            integer(c_int32_t), value :: ver
            integer(c_int32_t), intent(inout) :: val
        end subroutine get_rgb_value
        subroutine fill_surface$(xs, ys, scol, fcol) bind(c, name='ofui_cw_fill_surface')
            import c_int32_t
            integer(c_int32_t), value :: xs
            integer(c_int32_t), value :: ys
            integer(c_int32_t), value :: scol
            integer(c_int32_t), value :: fcol
        end subroutine fill_surface$
        subroutine fill_surface(xs, ys, scol, fcol) bind(c, name='ofui_cw_fill_surface')
            import c_int32_t
            integer(c_int32_t), value :: xs
            integer(c_int32_t), value :: ys
            integer(c_int32_t), value :: scol
            integer(c_int32_t), value :: fcol
        end subroutine fill_surface
        subroutine fill_to_border$(xs, ys, fcol, bcol) bind(c, name='ofui_cw_fill_to_border')
            import c_int32_t
            integer(c_int32_t), value :: xs
            integer(c_int32_t), value :: ys
            integer(c_int32_t), value :: fcol
            integer(c_int32_t), value :: bcol
        end subroutine fill_to_border$
        subroutine fill_to_border(xs, ys, fcol, bcol) bind(c, name='ofui_cw_fill_to_border')
            import c_int32_t
            integer(c_int32_t), value :: xs
            integer(c_int32_t), value :: ys
            integer(c_int32_t), value :: fcol
            integer(c_int32_t), value :: bcol
        end subroutine fill_to_border
        subroutine set_line_width$(v) bind(c, name='ofui_cw_set_line_width')
            import c_int32_t
            integer(c_int32_t), value :: v
        end subroutine set_line_width$
        subroutine set_line_width(v) bind(c, name='ofui_cw_set_line_width')
            import c_int32_t
            integer(c_int32_t), value :: v
        end subroutine set_line_width
        subroutine set_line_style$(v) bind(c, name='ofui_cw_set_line_style')
            import c_int32_t
            integer(c_int32_t), value :: v
        end subroutine set_line_style$
        subroutine set_line_style(v) bind(c, name='ofui_cw_set_line_style')
            import c_int32_t
            integer(c_int32_t), value :: v
        end subroutine set_line_style
        subroutine set_dash_array$(arr, sz) bind(c, name='ofui_cw_set_dash_array')
            import c_double, c_int32_t
            real(c_double), intent(inout) :: arr(*)
            integer(c_int32_t), value :: sz
        end subroutine set_dash_array$
        subroutine set_dash_array(arr, sz) bind(c, name='ofui_cw_set_dash_array')
            import c_double, c_int32_t
            real(c_double), intent(inout) :: arr(*)
            integer(c_int32_t), value :: sz
        end subroutine set_dash_array
        integer(c_int32_t) function set_miter_limit$(lim) bind(c, name='ofui_cw_set_miter_limit')
            import c_int32_t
            integer(c_int32_t), value :: lim
        end function set_miter_limit$
        integer(c_int32_t) function set_miter_limit(lim) bind(c, name='ofui_cw_set_miter_limit')
            import c_int32_t
            integer(c_int32_t), value :: lim
        end function set_miter_limit
        integer(c_int32_t) function set_smoothing_mode$(mode) bind(c, name='ofui_cw_set_smoothing_mode')
            import c_int32_t
            integer(c_int32_t), value :: mode
        end function set_smoothing_mode$
        integer(c_int32_t) function set_smoothing_mode(mode) bind(c, name='ofui_cw_set_smoothing_mode')
            import c_int32_t
            integer(c_int32_t), value :: mode
        end function set_smoothing_mode
        subroutine set_opacity$(op) bind(c, name='ofui_cw_set_opacity')
            import c_int32_t
            integer(c_int32_t), value :: op
        end subroutine set_opacity$
        subroutine set_opacity(op) bind(c, name='ofui_cw_set_opacity')
            import c_int32_t
            integer(c_int32_t), value :: op
        end subroutine set_opacity
        subroutine graphics_write_mode$(mode) bind(c, name='ofui_cw_graphics_write_mode')
            import c_int32_t
            integer(c_int32_t), value :: mode
        end subroutine graphics_write_mode$
        subroutine graphics_write_mode(mode) bind(c, name='ofui_cw_graphics_write_mode')
            import c_int32_t
            integer(c_int32_t), value :: mode
        end subroutine graphics_write_mode
        subroutine scroll_graphics$(dx, dy, l, t, r, b, sw, col) bind(c, name='ofui_cw_scroll_graphics')
            import c_int32_t
            integer(c_int32_t), value :: dx
            integer(c_int32_t), value :: dy
            integer(c_int32_t), value :: l
            integer(c_int32_t), value :: t
            integer(c_int32_t), value :: r
            integer(c_int32_t), value :: b
            integer(c_int32_t), value :: sw
            integer(c_int32_t), value :: col
        end subroutine scroll_graphics$
        subroutine scroll_graphics(dx, dy, l, t, r, b, sw, col) bind(c, name='ofui_cw_scroll_graphics')
            import c_int32_t
            integer(c_int32_t), value :: dx
            integer(c_int32_t), value :: dy
            integer(c_int32_t), value :: l
            integer(c_int32_t), value :: t
            integer(c_int32_t), value :: r
            integer(c_int32_t), value :: b
            integer(c_int32_t), value :: sw
            integer(c_int32_t), value :: col
        end subroutine scroll_graphics
        subroutine set_update_rectangle$(x1, y1, x2, y2) bind(c, name='ofui_cw_set_update_rectangle')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
        end subroutine set_update_rectangle$
        subroutine set_update_rectangle(x1, y1, x2, y2) bind(c, name='ofui_cw_set_update_rectangle')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
        end subroutine set_update_rectangle
        subroutine perform_graphics_update$() bind(c, name='ofui_cw_perform_graphics_update')
        end subroutine perform_graphics_update$
        subroutine perform_graphics_update() bind(c, name='ofui_cw_perform_graphics_update')
        end subroutine perform_graphics_update
        subroutine set_graphics_selection$(mode) bind(c, name='ofui_cw_set_graphics_selection')
            import c_int32_t
            integer(c_int32_t), value :: mode
        end subroutine set_graphics_selection$
        subroutine set_graphics_selection(mode) bind(c, name='ofui_cw_set_graphics_selection')
            import c_int32_t
            integer(c_int32_t), value :: mode
        end subroutine set_graphics_selection
        subroutine get_graphics_selected_area$(x1, y1, x2, y2) bind(c, name='ofui_cw_get_graphics_selected_area')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: x1
            integer(c_int32_t), intent(inout) :: y1
            integer(c_int32_t), intent(inout) :: x2
            integer(c_int32_t), intent(inout) :: y2
        end subroutine get_graphics_selected_area$
        subroutine get_graphics_selected_area(x1, y1, x2, y2) bind(c, name='ofui_cw_get_graphics_selected_area')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: x1
            integer(c_int32_t), intent(inout) :: y1
            integer(c_int32_t), intent(inout) :: x2
            integer(c_int32_t), intent(inout) :: y2
        end subroutine get_graphics_selected_area
        subroutine get_graphical_resolution$(w, h) bind(c, name='ofui_cw_get_graphical_resolution')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end subroutine get_graphical_resolution$
        subroutine get_graphical_resolution(w, h) bind(c, name='ofui_cw_get_graphical_resolution')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end subroutine get_graphical_resolution
        subroutine get_mouse_info$(x, y, flags) bind(c, name='ofui_cw_get_mouse_info')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: x
            integer(c_int32_t), intent(inout) :: y
            integer(c_int32_t), intent(inout) :: flags
        end subroutine get_mouse_info$
        subroutine get_mouse_info(x, y, flags) bind(c, name='ofui_cw_get_mouse_info')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: x
            integer(c_int32_t), intent(inout) :: y
            integer(c_int32_t), intent(inout) :: flags
        end subroutine get_mouse_info
        integer(c_int32_t) function get_matched_colour$(col) bind(c, name='ofui_cw_get_matched_colour')
            import c_int32_t
            integer(c_int32_t), value :: col
        end function get_matched_colour$
        integer(c_int32_t) function get_matched_colour(col) bind(c, name='ofui_cw_get_matched_colour')
            import c_int32_t
            integer(c_int32_t), value :: col
        end function get_matched_colour
        integer(c_int32_t) function get_nearest_screen_colour$(col) bind(c, name='ofui_cw_get_nearest_screen_colour')
            import c_int32_t
            integer(c_int32_t), value :: col
        end function get_nearest_screen_colour$
        integer(c_int32_t) function get_nearest_screen_colour(col) bind(c, name='ofui_cw_get_nearest_screen_colour')
            import c_int32_t
            integer(c_int32_t), value :: col
        end function get_nearest_screen_colour
        subroutine use_approximate_colours$(b) bind(c, name='ofui_cw_use_approximate_colours')
            import c_int32_t
            integer(c_int32_t), value :: b
        end subroutine use_approximate_colours$
        subroutine use_approximate_colours(b) bind(c, name='ofui_cw_use_approximate_colours')
            import c_int32_t
            integer(c_int32_t), value :: b
        end subroutine use_approximate_colours
        integer(c_int32_t) function use_rgb_colours$(uid, b) bind(c, name='ofui_cw_use_rgb_colours')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: b
        end function use_rgb_colours$
        integer(c_int32_t) function use_rgb_colours(uid, b) bind(c, name='ofui_cw_use_rgb_colours')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: b
        end function use_rgb_colours
        subroutine set_rgb_colours_default$(b) bind(c, name='ofui_cw_set_rgb_colours_default')
            import c_int32_t
            integer(c_int32_t), value :: b
        end subroutine set_rgb_colours_default$
        subroutine set_rgb_colours_default(b) bind(c, name='ofui_cw_set_rgb_colours_default')
            import c_int32_t
            integer(c_int32_t), value :: b
        end subroutine set_rgb_colours_default
        integer(c_int32_t) function c_ofui_cw_high_colour_mode() bind(c, name='ofui_cw_high_colour_mode')
            import c_int32_t
        end function c_ofui_cw_high_colour_mode
        integer(c_int32_t) function create_graphics_region$(uid, w, h) bind(c, name='ofui_cw_create_graphics_region')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
        end function create_graphics_region$
        integer(c_int32_t) function create_graphics_region(uid, w, h) bind(c, name='ofui_cw_create_graphics_region')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
        end function create_graphics_region
        integer(c_int32_t) function new_graphics_region$(uid, w, h, col) bind(c, name='ofui_cw_new_graphics_region')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
            integer(c_int32_t), value :: col
        end function new_graphics_region$
        integer(c_int32_t) function new_graphics_region(uid, w, h, col) bind(c, name='ofui_cw_new_graphics_region')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: h
            integer(c_int32_t), value :: col
        end function new_graphics_region
        integer(c_int32_t) function delete_graphics_region$(uid) bind(c, name='ofui_cw_delete_graphics_region')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function delete_graphics_region$
        integer(c_int32_t) function delete_graphics_region(uid) bind(c, name='ofui_cw_delete_graphics_region')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function delete_graphics_region
        integer(c_int32_t) function select_graphics_region$(h) bind(c, name='ofui_cw_select_graphics_region')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: h
        end function select_graphics_region$
        integer(c_int32_t) function select_graphics_region(h) bind(c, name='ofui_cw_select_graphics_region')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: h
        end function select_graphics_region
        integer(c_int32_t) function select_graphics_object$(uid) bind(c, name='ofui_cw_select_graphics_object')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function select_graphics_object$
        integer(c_int32_t) function select_graphics_object(uid) bind(c, name='ofui_cw_select_graphics_object')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function select_graphics_object
        integer(c_int64_t) function get_current_graphics_region$() bind(c, name='ofui_cw_get_current_graphics_region')
            import c_int64_t
        end function get_current_graphics_region$
        integer(c_int64_t) function get_current_graphics_region() bind(c, name='ofui_cw_get_current_graphics_region')
            import c_int64_t
        end function get_current_graphics_region
        integer(c_int32_t) function copy_graphics_region$(dst, dx, dy, dw, dh, src, sx, sy, sw, sh) bind(c, name='ofui_cw_copy_graphics_region')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: dst
            integer(c_int32_t), value :: dx
            integer(c_int32_t), value :: dy
            integer(c_int32_t), value :: dw
            integer(c_int32_t), value :: dh
            integer(c_int64_t), value :: src
            integer(c_int32_t), value :: sx
            integer(c_int32_t), value :: sy
            integer(c_int32_t), value :: sw
            integer(c_int32_t), value :: sh
        end function copy_graphics_region$
        integer(c_int32_t) function copy_graphics_region(dst, dx, dy, dw, dh, src, sx, sy, sw, sh) bind(c, name='ofui_cw_copy_graphics_region')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: dst
            integer(c_int32_t), value :: dx
            integer(c_int32_t), value :: dy
            integer(c_int32_t), value :: dw
            integer(c_int32_t), value :: dh
            integer(c_int64_t), value :: src
            integer(c_int32_t), value :: sx
            integer(c_int32_t), value :: sy
            integer(c_int32_t), value :: sw
            integer(c_int32_t), value :: sh
        end function copy_graphics_region
        integer(c_int32_t) function graphics_to_clipboard$(x1, y1, x2, y2) bind(c, name='ofui_cw_graphics_to_clipboard')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
        end function graphics_to_clipboard$
        integer(c_int32_t) function graphics_to_clipboard(x1, y1, x2, y2) bind(c, name='ofui_cw_graphics_to_clipboard')
            import c_int32_t
            integer(c_int32_t), value :: x1
            integer(c_int32_t), value :: y1
            integer(c_int32_t), value :: x2
            integer(c_int32_t), value :: y2
        end function graphics_to_clipboard
        integer(c_int64_t) function add_graphics_icon$(name, x, y, w, d) bind(c, name='ofui_cw_add_graphics_icon')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: name
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: d
        end function add_graphics_icon$
        integer(c_int64_t) function add_graphics_icon(name, x, y, w, d) bind(c, name='ofui_cw_add_graphics_icon')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: name
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
            integer(c_int32_t), value :: w
            integer(c_int32_t), value :: d
        end function add_graphics_icon
        subroutine remove_graphics_icon$(h) bind(c, name='ofui_cw_remove_graphics_icon')
            import c_int64_t
            integer(c_int64_t), value :: h
        end subroutine remove_graphics_icon$
        subroutine remove_graphics_icon(h) bind(c, name='ofui_cw_remove_graphics_icon')
            import c_int64_t
            integer(c_int64_t), value :: h
        end subroutine remove_graphics_icon
        integer(c_int64_t) function import_bmp$(fname, err) bind(c, name='ofui_cw_import_bmp')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end function import_bmp$
        integer(c_int64_t) function import_bmp(fname, err) bind(c, name='ofui_cw_import_bmp')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end function import_bmp
        subroutine export_bmp$(hdib, fname, err) bind(c, name='ofui_cw_export_bmp')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine export_bmp$
        subroutine export_bmp(hdib, fname, err) bind(c, name='ofui_cw_export_bmp')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine export_bmp
        subroutine write_graphics_to_bmp$(fname, err) bind(c, name='ofui_cw_write_graphics_to_bmp')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine write_graphics_to_bmp$
        subroutine write_graphics_to_bmp(fname, err) bind(c, name='ofui_cw_write_graphics_to_bmp')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine write_graphics_to_bmp
        integer(c_int64_t) function import_gif$(fname, imgn, nimgs, err) bind(c, name='ofui_cw_import_gif')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: imgn
            integer(c_int32_t), intent(inout) :: nimgs
            integer(c_int32_t), intent(inout) :: err
        end function import_gif$
        integer(c_int64_t) function import_gif(fname, imgn, nimgs, err) bind(c, name='ofui_cw_import_gif')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: imgn
            integer(c_int32_t), intent(inout) :: nimgs
            integer(c_int32_t), intent(inout) :: err
        end function import_gif
        subroutine export_gif$(hdib, fname, err) bind(c, name='ofui_cw_export_gif')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine export_gif$
        subroutine export_gif(hdib, fname, err) bind(c, name='ofui_cw_export_gif')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine export_gif
        subroutine export_pcx$(hdib, fname, err) bind(c, name='ofui_cw_export_pcx')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine export_pcx$
        subroutine export_pcx(hdib, fname, err) bind(c, name='ofui_cw_export_pcx')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine export_pcx
        subroutine write_graphics_to_pcx$(fname, err) bind(c, name='ofui_cw_write_graphics_to_pcx')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine write_graphics_to_pcx$
        subroutine write_graphics_to_pcx(fname, err) bind(c, name='ofui_cw_write_graphics_to_pcx')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: err
        end subroutine write_graphics_to_pcx
        integer(c_int32_t) function import_image$(rsc, x, y) bind(c, name='ofui_cw_import_image')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: rsc
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end function import_image$
        integer(c_int32_t) function import_image(rsc, x, y) bind(c, name='ofui_cw_import_image')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: rsc
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end function import_image
        integer(c_int32_t) function import_file_image$(fname, x, y) bind(c, name='ofui_cw_import_file_image')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end function import_file_image$
        integer(c_int32_t) function import_file_image(fname, x, y) bind(c, name='ofui_cw_import_file_image')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end function import_file_image
        integer(c_int32_t) function import_tex_object$(tex, x, y) bind(c, name='ofui_cw_import_tex_object')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: tex
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end function import_tex_object$
        integer(c_int32_t) function import_tex_object(tex, x, y) bind(c, name='ofui_cw_import_tex_object')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: tex
            integer(c_int32_t), value :: x
            integer(c_int32_t), value :: y
        end function import_tex_object
        subroutine get_im_info$(fname, w, h, nc, ni, fmt, err) bind(c, name='ofui_cw_get_im_info')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
            integer(c_int32_t), intent(inout) :: nc
            integer(c_int32_t), intent(inout) :: ni
            integer(c_int32_t), intent(inout) :: fmt
            integer(c_int32_t), intent(inout) :: err
        end subroutine get_im_info$
        subroutine get_im_info(fname, w, h, nc, ni, fmt, err) bind(c, name='ofui_cw_get_im_info')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
            integer(c_int32_t), intent(inout) :: nc
            integer(c_int32_t), intent(inout) :: ni
            integer(c_int32_t), intent(inout) :: fmt
            integer(c_int32_t), intent(inout) :: err
        end subroutine get_im_info
        integer(c_int64_t) function create_bitmap$(ptr) bind(c, name='ofui_cw_create_bitmap')
            import c_int64_t
            integer(c_int64_t), value :: ptr
        end function create_bitmap$
        integer(c_int64_t) function create_bitmap(ptr) bind(c, name='ofui_cw_create_bitmap')
            import c_int64_t
            integer(c_int64_t), value :: ptr
        end function create_bitmap
        integer(c_int64_t) function make_bitmap$(data, xr, yr) bind(c, name='ofui_cw_make_bitmap')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: data
            integer(c_int32_t), value :: xr
            integer(c_int32_t), value :: yr
        end function make_bitmap$
        integer(c_int64_t) function make_bitmap(data, xr, yr) bind(c, name='ofui_cw_make_bitmap')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: data
            integer(c_int32_t), value :: xr
            integer(c_int32_t), value :: yr
        end function make_bitmap
        integer(c_int64_t) function make_icon$(data) bind(c, name='ofui_cw_make_icon')
            import c_char, c_int64_t
            character(len=*, kind=c_char), intent(in) :: data
        end function make_icon$
        integer(c_int64_t) function make_icon(data) bind(c, name='ofui_cw_make_icon')
            import c_char, c_int64_t
            character(len=*, kind=c_char), intent(in) :: data
        end function make_icon
        integer(c_int64_t) function create_cursor$(ptr) bind(c, name='ofui_cw_create_cursor')
            import c_int64_t
            integer(c_int64_t), value :: ptr
        end function create_cursor$
        integer(c_int64_t) function create_cursor(ptr) bind(c, name='ofui_cw_create_cursor')
            import c_int64_t
            integer(c_int64_t), value :: ptr
        end function create_cursor
        subroutine activate_bitmap_palette$(dc) bind(c, name='ofui_cw_activate_bitmap_palette')
            import c_int32_t
            integer(c_int32_t), value :: dc
        end subroutine activate_bitmap_palette$
        subroutine activate_bitmap_palette(dc) bind(c, name='ofui_cw_activate_bitmap_palette')
            import c_int32_t
            integer(c_int32_t), value :: dc
        end subroutine activate_bitmap_palette
        integer(c_int32_t) function attach_bitmap_palette$(hdc, p) bind(c, name='ofui_cw_attach_bitmap_palette')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdc
            integer(c_int64_t), value :: p
        end function attach_bitmap_palette$
        integer(c_int32_t) function attach_bitmap_palette(hdc, p) bind(c, name='ofui_cw_attach_bitmap_palette')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdc
            integer(c_int64_t), value :: p
        end function attach_bitmap_palette
        subroutine winop_int$(fmt, dval) bind(c, name='ofui_cw_winop_int')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fmt
            integer(c_int32_t), value :: dval
        end subroutine winop_int$
        subroutine winop_int(fmt, dval) bind(c, name='ofui_cw_winop_int')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fmt
            integer(c_int32_t), value :: dval
        end subroutine winop_int
        subroutine winop_flt$(fmt, fval) bind(c, name='ofui_cw_winop_flt')
            import c_char, c_double
            character(len=*, kind=c_char), intent(in) :: fmt
            real(c_double), value :: fval
        end subroutine winop_flt$
        subroutine winop_flt(fmt, fval) bind(c, name='ofui_cw_winop_flt')
            import c_char, c_double
            character(len=*, kind=c_char), intent(in) :: fmt
            real(c_double), value :: fval
        end subroutine winop_flt
        subroutine winop_clr$(fmt, cval) bind(c, name='ofui_cw_winop_clr')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fmt
            integer(c_int32_t), value :: cval
        end subroutine winop_clr$
        subroutine winop_clr(fmt, cval) bind(c, name='ofui_cw_winop_clr')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fmt
            integer(c_int32_t), value :: cval
        end subroutine winop_clr
        subroutine winop_str$(fmt, sval) bind(c, name='ofui_cw_winop_str')
            import c_char
            character(len=*, kind=c_char), intent(in) :: fmt
            character(len=*, kind=c_char), intent(in) :: sval
        end subroutine winop_str$
        subroutine winop_str(fmt, sval) bind(c, name='ofui_cw_winop_str')
            import c_char
            character(len=*, kind=c_char), intent(in) :: fmt
            character(len=*, kind=c_char), intent(in) :: sval
        end subroutine winop_str
        subroutine c_ofui_cw_winop_fun(fmt, fun) bind(c, name='ofui_cw_winop_fun')
            import c_char, cw_real_fn_i
            character(len=*, kind=c_char), intent(in) :: fmt
            procedure(cw_real_fn_i) :: fun
        end subroutine c_ofui_cw_winop_fun
        integer(c_int32_t) function change_plot_int$(id, opt, idx, dval) bind(c, name='ofui_cw_change_plot_int')
            import c_char, c_int32_t
            integer(c_int32_t), value :: id
            character(len=*, kind=c_char), intent(in) :: opt
            integer(c_int32_t), value :: idx
            integer(c_int32_t), value :: dval
        end function change_plot_int$
        integer(c_int32_t) function change_plot_int(id, opt, idx, dval) bind(c, name='ofui_cw_change_plot_int')
            import c_char, c_int32_t
            integer(c_int32_t), value :: id
            character(len=*, kind=c_char), intent(in) :: opt
            integer(c_int32_t), value :: idx
            integer(c_int32_t), value :: dval
        end function change_plot_int
        integer(c_int32_t) function change_plot_dbl$(id, opt, idx, fval) bind(c, name='ofui_cw_change_plot_dbl')
            import c_char, c_double, c_int32_t
            integer(c_int32_t), value :: id
            character(len=*, kind=c_char), intent(in) :: opt
            integer(c_int32_t), value :: idx
            real(c_double), value :: fval
        end function change_plot_dbl$
        integer(c_int32_t) function change_plot_dbl(id, opt, idx, fval) bind(c, name='ofui_cw_change_plot_dbl')
            import c_char, c_double, c_int32_t
            integer(c_int32_t), value :: id
            character(len=*, kind=c_char), intent(in) :: opt
            integer(c_int32_t), value :: idx
            real(c_double), value :: fval
        end function change_plot_dbl
        integer(c_int32_t) function change_plot_chr$(id, opt, idx, sval) bind(c, name='ofui_cw_change_plot_chr')
            import c_char, c_int32_t
            integer(c_int32_t), value :: id
            character(len=*, kind=c_char), intent(in) :: opt
            integer(c_int32_t), value :: idx
            character(len=*, kind=c_char), intent(in) :: sval
        end function change_plot_chr$
        integer(c_int32_t) function change_plot_chr(id, opt, idx, sval) bind(c, name='ofui_cw_change_plot_chr')
            import c_char, c_int32_t
            integer(c_int32_t), value :: id
            character(len=*, kind=c_char), intent(in) :: opt
            integer(c_int32_t), value :: idx
            character(len=*, kind=c_char), intent(in) :: sval
        end function change_plot_chr
        integer(c_int32_t) function get_plot_point$(x, y, xpix, ypix) bind(c, name='ofui_cw_get_plot_point')
            import c_double, c_int32_t
            real(c_double), value :: x
            real(c_double), value :: y
            real(c_double), intent(inout) :: xpix
            real(c_double), intent(inout) :: ypix
        end function get_plot_point$
        integer(c_int32_t) function get_plot_point(x, y, xpix, ypix) bind(c, name='ofui_cw_get_plot_point')
            import c_double, c_int32_t
            real(c_double), value :: x
            real(c_double), value :: y
            real(c_double), intent(inout) :: xpix
            real(c_double), intent(inout) :: ypix
        end function get_plot_point
        integer(c_int32_t) function get_plot_data$(ix, iy, x, y) bind(c, name='ofui_cw_get_plot_data')
            import c_double, c_int32_t
            integer(c_int32_t), value :: ix
            integer(c_int32_t), value :: iy
            real(c_double), intent(inout) :: x
            real(c_double), intent(inout) :: y
        end function get_plot_data$
        integer(c_int32_t) function get_plot_data(ix, iy, x, y) bind(c, name='ofui_cw_get_plot_data')
            import c_double, c_int32_t
            integer(c_int32_t), value :: ix
            integer(c_int32_t), value :: iy
            real(c_double), intent(inout) :: x
            real(c_double), intent(inout) :: y
        end function get_plot_data
        subroutine plot_redraw$() bind(c, name='ofui_cw_plot_redraw')
        end subroutine plot_redraw$
        subroutine plot_redraw() bind(c, name='ofui_cw_plot_redraw')
        end subroutine plot_redraw
        subroutine simpleplot_redraw$() bind(c, name='ofui_cw_simpleplot_redraw')
        end subroutine simpleplot_redraw$
        subroutine simpleplot_redraw() bind(c, name='ofui_cw_simpleplot_redraw')
        end subroutine simpleplot_redraw
        subroutine advance_edit_buffer$(n) bind(c, name='ofui_cw_advance_edit_buffer')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine advance_edit_buffer$
        subroutine advance_edit_buffer(n) bind(c, name='ofui_cw_advance_edit_buffer')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine advance_edit_buffer
        subroutine scroll_edit_buffer$(n) bind(c, name='ofui_cw_scroll_edit_buffer')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine scroll_edit_buffer$
        subroutine scroll_edit_buffer(n) bind(c, name='ofui_cw_scroll_edit_buffer')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine scroll_edit_buffer
        subroutine set_edit_first_line$(n) bind(c, name='ofui_cw_set_edit_first_line')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine set_edit_first_line$
        subroutine set_edit_first_line(n) bind(c, name='ofui_cw_set_edit_first_line')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine set_edit_first_line
        subroutine edit_window_top_left$(line, col) bind(c, name='ofui_cw_edit_window_top_left')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: line
            integer(c_int32_t), intent(inout) :: col
        end subroutine edit_window_top_left$
        subroutine edit_window_top_left(line, col) bind(c, name='ofui_cw_edit_window_top_left')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: line
            integer(c_int32_t), intent(inout) :: col
        end subroutine edit_window_top_left
        subroutine edit_move_end$() bind(c, name='ofui_cw_edit_move_end')
        end subroutine edit_move_end$
        subroutine edit_move_end() bind(c, name='ofui_cw_edit_move_end')
        end subroutine edit_move_end
        subroutine edit_move_home$() bind(c, name='ofui_cw_edit_move_home')
        end subroutine edit_move_home$
        subroutine edit_move_home() bind(c, name='ofui_cw_edit_move_home')
        end subroutine edit_move_home
        subroutine edit_move_bof$() bind(c, name='ofui_cw_edit_move_bof')
        end subroutine edit_move_bof$
        subroutine edit_move_bof() bind(c, name='ofui_cw_edit_move_bof')
        end subroutine edit_move_bof
        subroutine edit_move_tof$() bind(c, name='ofui_cw_edit_move_tof')
        end subroutine edit_move_tof$
        subroutine edit_move_tof() bind(c, name='ofui_cw_edit_move_tof')
        end subroutine edit_move_tof
        subroutine edit_delete_lines$(n) bind(c, name='ofui_cw_edit_delete_lines')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine edit_delete_lines$
        subroutine edit_delete_lines(n) bind(c, name='ofui_cw_edit_delete_lines')
            import c_int32_t
            integer(c_int32_t), value :: n
        end subroutine edit_delete_lines
        subroutine edit_clipboard_copy$() bind(c, name='ofui_cw_edit_clipboard_copy')
        end subroutine edit_clipboard_copy$
        subroutine edit_clipboard_copy() bind(c, name='ofui_cw_edit_clipboard_copy')
        end subroutine edit_clipboard_copy
        subroutine edit_clipboard_cut$() bind(c, name='ofui_cw_edit_clipboard_cut')
        end subroutine edit_clipboard_cut$
        subroutine edit_clipboard_cut() bind(c, name='ofui_cw_edit_clipboard_cut')
        end subroutine edit_clipboard_cut
        subroutine edit_clipboard_paste$() bind(c, name='ofui_cw_edit_clipboard_paste')
        end subroutine edit_clipboard_paste$
        subroutine edit_clipboard_paste() bind(c, name='ofui_cw_edit_clipboard_paste')
        end subroutine edit_clipboard_paste
        subroutine edit_open_line_mark$() bind(c, name='ofui_cw_edit_open_line_mark')
        end subroutine edit_open_line_mark$
        subroutine edit_open_line_mark() bind(c, name='ofui_cw_edit_open_line_mark')
        end subroutine edit_open_line_mark
        subroutine edit_open_block_mark$() bind(c, name='ofui_cw_edit_open_block_mark')
        end subroutine edit_open_block_mark$
        subroutine edit_open_block_mark() bind(c, name='ofui_cw_edit_open_block_mark')
        end subroutine edit_open_block_mark
        subroutine edit_close_mark$() bind(c, name='ofui_cw_edit_close_mark')
        end subroutine edit_close_mark$
        subroutine edit_close_mark() bind(c, name='ofui_cw_edit_close_mark')
        end subroutine edit_close_mark
        subroutine edit_refresh$() bind(c, name='ofui_cw_edit_refresh')
        end subroutine edit_refresh$
        subroutine edit_refresh() bind(c, name='ofui_cw_edit_refresh')
        end subroutine edit_refresh
        integer(c_int32_t) function editfilecloseprompt$(hwnd) bind(c, name='ofui_cw_editfilecloseprompt')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilecloseprompt$
        integer(c_int32_t) function editfilecloseprompt(hwnd) bind(c, name='ofui_cw_editfilecloseprompt')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilecloseprompt
        integer(c_int32_t) function editfilemodified$(hwnd) bind(c, name='ofui_cw_editfilemodified')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilemodified$
        integer(c_int32_t) function editfilemodified(hwnd) bind(c, name='ofui_cw_editfilemodified')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilemodified
        integer(c_int32_t) function editfilesave$(hwnd) bind(c, name='ofui_cw_editfilesave')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilesave$
        integer(c_int32_t) function editfilesave(hwnd) bind(c, name='ofui_cw_editfilesave')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilesave
        integer(c_int32_t) function editfilesaveas$(hwnd) bind(c, name='ofui_cw_editfilesaveas')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilesaveas$
        integer(c_int32_t) function editfilesaveas(hwnd) bind(c, name='ofui_cw_editfilesaveas')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
        end function editfilesaveas
        subroutine getedittext$(hwnd, buf) bind(c, name='ofui_cw_getedittext')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(inout) :: buf
        end subroutine getedittext$
        subroutine getedittext(hwnd, buf) bind(c, name='ofui_cw_getedittext')
            import c_char, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(inout) :: buf
        end subroutine getedittext
        integer(c_int32_t) function open_edit_file$(fname) bind(c, name='ofui_cw_open_edit_file')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
        end function open_edit_file$
        integer(c_int32_t) function open_edit_file(fname) bind(c, name='ofui_cw_open_edit_file')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
        end function open_edit_file
        subroutine insert_edit_string$(s) bind(c, name='ofui_cw_insert_edit_string')
            import c_char
            character(len=*, kind=c_char), intent(in) :: s
        end subroutine insert_edit_string$
        subroutine insert_edit_string(s) bind(c, name='ofui_cw_insert_edit_string')
            import c_char
            character(len=*, kind=c_char), intent(in) :: s
        end subroutine insert_edit_string
        integer(c_int32_t) function find_edit_string$(s) bind(c, name='ofui_cw_find_edit_string')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: s
        end function find_edit_string$
        integer(c_int32_t) function find_edit_string(s) bind(c, name='ofui_cw_find_edit_string')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: s
        end function find_edit_string
        integer(c_int32_t) function find_replace_edit_string$(find_s, rep_s) bind(c, name='ofui_cw_find_replace_edit_string')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: find_s
            character(len=*, kind=c_char), intent(in) :: rep_s
        end function find_replace_edit_string$
        integer(c_int32_t) function find_replace_edit_string(find_s, rep_s) bind(c, name='ofui_cw_find_replace_edit_string')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: find_s
            character(len=*, kind=c_char), intent(in) :: rep_s
        end function find_replace_edit_string
        subroutine next_edit_operation$() bind(c, name='ofui_cw_next_edit_operation')
        end subroutine next_edit_operation$
        subroutine next_edit_operation() bind(c, name='ofui_cw_next_edit_operation')
        end subroutine next_edit_operation
        subroutine undo_edit_change$() bind(c, name='ofui_cw_undo_edit_change')
        end subroutine undo_edit_change$
        subroutine undo_edit_change() bind(c, name='ofui_cw_undo_edit_change')
        end subroutine undo_edit_change
        integer(c_int32_t) function choose_colour$() bind(c, name='ofui_cw_choose_colour')
            import c_int32_t
        end function choose_colour$
        integer(c_int32_t) function choose_colour() bind(c, name='ofui_cw_choose_colour')
            import c_int32_t
        end function choose_colour
        subroutine choose_colour_ex$(col, custom, flags) bind(c, name='ofui_cw_choose_colour_ex')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: col
            integer(c_int32_t), intent(inout) :: custom(*)
            integer(c_int32_t), value :: flags
        end subroutine choose_colour_ex$
        subroutine choose_colour_ex(col, custom, flags) bind(c, name='ofui_cw_choose_colour_ex')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: col
            integer(c_int32_t), intent(inout) :: custom(*)
            integer(c_int32_t), value :: flags
        end subroutine choose_colour_ex
        subroutine choose_font$(rgbcol) bind(c, name='ofui_cw_choose_font')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: rgbcol
        end subroutine choose_font$
        subroutine choose_font(rgbcol) bind(c, name='ofui_cw_choose_font')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: rgbcol
        end subroutine choose_font
        subroutine get_filtered_file$(title, file, path, fnames, fspecs, nfilt, mustexist) bind(c, name='ofui_cw_get_filtered_file')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: title
            character(len=*, kind=c_char), intent(inout) :: file
            character(len=*, kind=c_char), intent(inout) :: path
            character(len=*, kind=c_char), intent(in) :: fnames
            character(len=*, kind=c_char), intent(in) :: fspecs
            integer(c_int32_t), value :: nfilt
            integer(c_int32_t), value :: mustexist
        end subroutine get_filtered_file$
        subroutine get_filtered_file(title, file, path, fnames, fspecs, nfilt, mustexist) bind(c, name='ofui_cw_get_filtered_file')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: title
            character(len=*, kind=c_char), intent(inout) :: file
            character(len=*, kind=c_char), intent(inout) :: path
            character(len=*, kind=c_char), intent(in) :: fnames
            character(len=*, kind=c_char), intent(in) :: fspecs
            integer(c_int32_t), value :: nfilt
            integer(c_int32_t), value :: mustexist
        end subroutine get_filtered_file
        integer(c_int32_t) function get_multiple_filenames$(title, buf) bind(c, name='ofui_cw_get_multiple_filenames')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: title
            character(len=*, kind=c_char), intent(inout) :: buf
        end function get_multiple_filenames$
        integer(c_int32_t) function get_multiple_filenames(title, buf) bind(c, name='ofui_cw_get_multiple_filenames')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: title
            character(len=*, kind=c_char), intent(inout) :: buf
        end function get_multiple_filenames
        integer(c_int32_t) function c_ofui_cw_browse_for_folder1(hwnd, instr, path, flags) bind(c, name='ofui_cw_browse_for_folder1')
            import c_char, c_int32_t, c_int64_t
            integer(c_int64_t), value :: hwnd
            character(len=*, kind=c_char), intent(in) :: instr
            character(len=*, kind=c_char), intent(inout) :: path
            integer(c_int32_t), value :: flags
        end function c_ofui_cw_browse_for_folder1
        integer(c_int32_t) function c_ofui_cw_find_file(dir, fname, cb) bind(c, name='ofui_cw_find_file')
            import c_char, c_int32_t, cw_cb_noarg_i
            character(len=*, kind=c_char), intent(in) :: dir
            character(len=*, kind=c_char), intent(in) :: fname
            procedure(cw_cb_noarg_i) :: cb
        end function c_ofui_cw_find_file
        subroutine set_open_dialog_path$(path) bind(c, name='ofui_cw_set_open_dialog_path')
            import c_char
            character(len=*, kind=c_char), intent(in) :: path
        end subroutine set_open_dialog_path$
        subroutine set_open_dialog_path(path) bind(c, name='ofui_cw_set_open_dialog_path')
            import c_char
            character(len=*, kind=c_char), intent(in) :: path
        end subroutine set_open_dialog_path
        integer(c_int32_t) function copy_to_clipboard$(buf, num, typ) bind(c, name='ofui_cw_copy_to_clipboard')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: buf
            integer(c_int32_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_to_clipboard$
        integer(c_int32_t) function copy_to_clipboard(buf, num, typ) bind(c, name='ofui_cw_copy_to_clipboard')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: buf
            integer(c_int32_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_to_clipboard
        integer(c_int32_t) function copy_to_clipboard64$(buf, num, typ) bind(c, name='ofui_cw_copy_to_clipboard64')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: buf
            integer(c_int64_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_to_clipboard64$
        integer(c_int32_t) function copy_to_clipboard64(buf, num, typ) bind(c, name='ofui_cw_copy_to_clipboard64')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: buf
            integer(c_int64_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_to_clipboard64
        integer(c_int32_t) function copy_from_clipboard$(buf, num, typ) bind(c, name='ofui_cw_copy_from_clipboard')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(inout) :: buf
            integer(c_int32_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_from_clipboard$
        integer(c_int32_t) function copy_from_clipboard(buf, num, typ) bind(c, name='ofui_cw_copy_from_clipboard')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(inout) :: buf
            integer(c_int32_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_from_clipboard
        integer(c_int32_t) function copy_from_clipboard64$(buf, num, typ) bind(c, name='ofui_cw_copy_from_clipboard64')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(inout) :: buf
            integer(c_int64_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_from_clipboard64$
        integer(c_int32_t) function copy_from_clipboard64(buf, num, typ) bind(c, name='ofui_cw_copy_from_clipboard64')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(inout) :: buf
            integer(c_int64_t), value :: num
            integer(c_int32_t), value :: typ
        end function copy_from_clipboard64
        integer(c_int32_t) function sizeof_clipboard_text$() bind(c, name='ofui_cw_sizeof_clipboard_text')
            import c_int32_t
        end function sizeof_clipboard_text$
        integer(c_int32_t) function sizeof_clipboard_text() bind(c, name='ofui_cw_sizeof_clipboard_text')
            import c_int32_t
        end function sizeof_clipboard_text
        integer(c_int64_t) function sizeof_clipboard_text64$() bind(c, name='ofui_cw_sizeof_clipboard_text64')
            import c_int64_t
        end function sizeof_clipboard_text64$
        integer(c_int64_t) function sizeof_clipboard_text64() bind(c, name='ofui_cw_sizeof_clipboard_text64')
            import c_int64_t
        end function sizeof_clipboard_text64
        integer(c_int32_t) function sizeof_clipboard_bitmap$(w, h) bind(c, name='ofui_cw_sizeof_clipboard_bitmap')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end function sizeof_clipboard_bitmap$
        integer(c_int32_t) function sizeof_clipboard_bitmap(w, h) bind(c, name='ofui_cw_sizeof_clipboard_bitmap')
            import c_int32_t
            integer(c_int32_t), intent(inout) :: w
            integer(c_int32_t), intent(inout) :: h
        end function sizeof_clipboard_bitmap
        integer(c_int32_t) function clipboard_to_screen_block$(hdib) bind(c, name='ofui_cw_clipboard_to_screen_block')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
        end function clipboard_to_screen_block$
        integer(c_int32_t) function clipboard_to_screen_block(hdib) bind(c, name='ofui_cw_clipboard_to_screen_block')
            import c_int32_t, c_int64_t
            integer(c_int64_t), value :: hdib
        end function clipboard_to_screen_block
        subroutine c_ofui_cw_set_timer(hwnd, interval, cb) bind(c, name='ofui_cw_set_timer')
            import c_double, c_int64_t, cw_cb_noarg_i
            integer(c_int64_t), value :: hwnd
            real(c_double), value :: interval
            procedure(cw_cb_noarg_i) :: cb
        end subroutine c_ofui_cw_set_timer
        subroutine c_ofui_cw_kill_timer(hwnd, cb) bind(c, name='ofui_cw_kill_timer')
            import c_int64_t, cw_cb_noarg_i
            integer(c_int64_t), value :: hwnd
            procedure(cw_cb_noarg_i) :: cb
        end subroutine c_ofui_cw_kill_timer
        subroutine change_timer_interval$(hwnd, interval) bind(c, name='ofui_cw_change_timer_interval')
            import c_double, c_int64_t
            integer(c_int64_t), value :: hwnd
            real(c_double), value :: interval
        end subroutine change_timer_interval$
        subroutine change_timer_interval(hwnd, interval) bind(c, name='ofui_cw_change_timer_interval')
            import c_double, c_int64_t
            integer(c_int64_t), value :: hwnd
            real(c_double), value :: interval
        end subroutine change_timer_interval
        integer(c_int32_t) function play_sound$(left, right, samples) bind(c, name='ofui_cw_play_sound')
            import c_int16_t, c_int32_t
            integer(c_int16_t), intent(inout) :: left(*)
            integer(c_int16_t), intent(inout) :: right(*)
            integer(c_int32_t), value :: samples
        end function play_sound$
        integer(c_int32_t) function play_sound(left, right, samples) bind(c, name='ofui_cw_play_sound')
            import c_int16_t, c_int32_t
            integer(c_int16_t), intent(inout) :: left(*)
            integer(c_int16_t), intent(inout) :: right(*)
            integer(c_int32_t), value :: samples
        end function play_sound
        integer(c_int32_t) function sound_playing$() bind(c, name='ofui_cw_sound_playing')
            import c_int32_t
        end function sound_playing$
        integer(c_int32_t) function sound_playing() bind(c, name='ofui_cw_sound_playing')
            import c_int32_t
        end function sound_playing
        integer(c_int32_t) function sound_sample_rate$() bind(c, name='ofui_cw_sound_sample_rate')
            import c_int32_t
        end function sound_sample_rate$
        integer(c_int32_t) function sound_sample_rate() bind(c, name='ofui_cw_sound_sample_rate')
            import c_int32_t
        end function sound_sample_rate
        subroutine set_sound_sample_rate$(rate) bind(c, name='ofui_cw_set_sound_sample_rate')
            import c_int32_t
            integer(c_int32_t), value :: rate
        end subroutine set_sound_sample_rate$
        subroutine set_sound_sample_rate(rate) bind(c, name='ofui_cw_set_sound_sample_rate')
            import c_int32_t
            integer(c_int32_t), value :: rate
        end subroutine set_sound_sample_rate
        integer(c_int64_t) function open_wav_file_read$(f, nc, ns, sr) bind(c, name='ofui_cw_open_wav_file_read')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: f
            integer(c_int32_t), intent(inout) :: nc
            integer(c_int32_t), intent(inout) :: ns
            integer(c_int32_t), intent(inout) :: sr
        end function open_wav_file_read$
        integer(c_int64_t) function open_wav_file_read(f, nc, ns, sr) bind(c, name='ofui_cw_open_wav_file_read')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: f
            integer(c_int32_t), intent(inout) :: nc
            integer(c_int32_t), intent(inout) :: ns
            integer(c_int32_t), intent(inout) :: sr
        end function open_wav_file_read
        integer(c_int64_t) function open_wav_file_write$(f, nc, sr) bind(c, name='ofui_cw_open_wav_file_write')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: f
            integer(c_int32_t), value :: nc
            integer(c_int32_t), value :: sr
        end function open_wav_file_write$
        integer(c_int64_t) function open_wav_file_write(f, nc, sr) bind(c, name='ofui_cw_open_wav_file_write')
            import c_char, c_int32_t, c_int64_t
            character(len=*, kind=c_char), intent(in) :: f
            integer(c_int32_t), value :: nc
            integer(c_int32_t), value :: sr
        end function open_wav_file_write
        subroutine close_wav_file$(h) bind(c, name='ofui_cw_close_wav_file')
            import c_int64_t
            integer(c_int64_t), value :: h
        end subroutine close_wav_file$
        subroutine close_wav_file(h) bind(c, name='ofui_cw_close_wav_file')
            import c_int64_t
            integer(c_int64_t), value :: h
        end subroutine close_wav_file
        subroutine wav_file_read$(h, l, r, n) bind(c, name='ofui_cw_wav_file_read')
            import c_int16_t, c_int32_t, c_int64_t
            integer(c_int64_t), value :: h
            integer(c_int16_t), intent(inout) :: l(*)
            integer(c_int16_t), intent(inout) :: r(*)
            integer(c_int32_t), value :: n
        end subroutine wav_file_read$
        subroutine wav_file_read(h, l, r, n) bind(c, name='ofui_cw_wav_file_read')
            import c_int16_t, c_int32_t, c_int64_t
            integer(c_int64_t), value :: h
            integer(c_int16_t), intent(inout) :: l(*)
            integer(c_int16_t), intent(inout) :: r(*)
            integer(c_int32_t), value :: n
        end subroutine wav_file_read
        subroutine wav_file_write$(h, l, r, n) bind(c, name='ofui_cw_wav_file_write')
            import c_int16_t, c_int32_t, c_int64_t
            integer(c_int64_t), value :: h
            integer(c_int16_t), intent(inout) :: l(*)
            integer(c_int16_t), intent(inout) :: r(*)
            integer(c_int32_t), value :: n
        end subroutine wav_file_write$
        subroutine wav_file_write(h, l, r, n) bind(c, name='ofui_cw_wav_file_write')
            import c_int16_t, c_int32_t, c_int64_t
            integer(c_int64_t), value :: h
            integer(c_int16_t), intent(inout) :: l(*)
            integer(c_int16_t), intent(inout) :: r(*)
            integer(c_int32_t), value :: n
        end subroutine wav_file_write
        subroutine write_wav_file$(f, ch, n, l, r) bind(c, name='ofui_cw_write_wav_file')
            import c_char, c_int16_t, c_int32_t
            character(len=*, kind=c_char), intent(in) :: f
            integer(c_int32_t), value :: ch
            integer(c_int32_t), value :: n
            integer(c_int16_t), intent(inout) :: l(*)
            integer(c_int16_t), intent(inout) :: r(*)
        end subroutine write_wav_file$
        subroutine write_wav_file(f, ch, n, l, r) bind(c, name='ofui_cw_write_wav_file')
            import c_char, c_int16_t, c_int32_t
            character(len=*, kind=c_char), intent(in) :: f
            integer(c_int32_t), value :: ch
            integer(c_int32_t), value :: n
            integer(c_int16_t), intent(inout) :: l(*)
            integer(c_int16_t), intent(inout) :: r(*)
        end subroutine write_wav_file
        integer(c_int32_t) function open_printer$(uid) bind(c, name='ofui_cw_open_printer')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function open_printer$
        integer(c_int32_t) function open_printer(uid) bind(c, name='ofui_cw_open_printer')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function open_printer
        integer(c_int32_t) function open_printer1$(uid) bind(c, name='ofui_cw_open_printer1')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function open_printer1$
        integer(c_int32_t) function open_printer1(uid) bind(c, name='ofui_cw_open_printer1')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function open_printer1
        integer(c_int32_t) function open_printer_to_file$(uid, fname) bind(c, name='ofui_cw_open_printer_to_file')
            import c_char, c_int32_t
            integer(c_int32_t), value :: uid
            character(len=*, kind=c_char), intent(in) :: fname
        end function open_printer_to_file$
        integer(c_int32_t) function open_printer_to_file(uid, fname) bind(c, name='ofui_cw_open_printer_to_file')
            import c_char, c_int32_t
            integer(c_int32_t), value :: uid
            character(len=*, kind=c_char), intent(in) :: fname
        end function open_printer_to_file
        integer(c_int32_t) function open_printer1_to_file$(uid, fname) bind(c, name='ofui_cw_open_printer1_to_file')
            import c_char, c_int32_t
            integer(c_int32_t), value :: uid
            character(len=*, kind=c_char), intent(in) :: fname
        end function open_printer1_to_file$
        integer(c_int32_t) function open_printer1_to_file(uid, fname) bind(c, name='ofui_cw_open_printer1_to_file')
            import c_char, c_int32_t
            integer(c_int32_t), value :: uid
            character(len=*, kind=c_char), intent(in) :: fname
        end function open_printer1_to_file
        integer(c_int32_t) function close_printer$(uid) bind(c, name='ofui_cw_close_printer')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_printer$
        integer(c_int32_t) function close_printer(uid) bind(c, name='ofui_cw_close_printer')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_printer
        integer(c_int32_t) function close_printer_only$(uid) bind(c, name='ofui_cw_close_printer_only')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_printer_only$
        integer(c_int32_t) function close_printer_only(uid) bind(c, name='ofui_cw_close_printer_only')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_printer_only
        subroutine new_page$() bind(c, name='ofui_cw_new_page')
        end subroutine new_page$
        subroutine new_page() bind(c, name='ofui_cw_new_page')
        end subroutine new_page
        integer(c_int32_t) function do_copies$(uid, num) bind(c, name='ofui_cw_do_copies')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: num
        end function do_copies$
        integer(c_int32_t) function do_copies(uid, num) bind(c, name='ofui_cw_do_copies')
            import c_int32_t
            integer(c_int32_t), value :: uid
            integer(c_int32_t), value :: num
        end function do_copies
        integer(c_int32_t) function c_ofui_cw_print_graphics(cb) bind(c, name='ofui_cw_print_graphics')
            import c_int32_t, cw_cb_noarg_i
            procedure(cw_cb_noarg_i) :: cb
        end function c_ofui_cw_print_graphics
        subroutine print_graphics_page$() bind(c, name='ofui_cw_print_graphics_page')
        end subroutine print_graphics_page$
        subroutine print_graphics_page() bind(c, name='ofui_cw_print_graphics_page')
        end subroutine print_graphics_page
        integer(c_int32_t) function select_printer$(dev, port) bind(c, name='ofui_cw_select_printer')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: dev
            character(len=*, kind=c_char), intent(in) :: port
        end function select_printer$
        integer(c_int32_t) function select_printer(dev, port) bind(c, name='ofui_cw_select_printer')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: dev
            character(len=*, kind=c_char), intent(in) :: port
        end function select_printer
        integer(c_int32_t) function get_printer_orientation$() bind(c, name='ofui_cw_get_printer_orientation')
            import c_int32_t
        end function get_printer_orientation$
        integer(c_int32_t) function get_printer_orientation() bind(c, name='ofui_cw_get_printer_orientation')
            import c_int32_t
        end function get_printer_orientation
        subroutine set_printer_orientation$(v) bind(c, name='ofui_cw_set_printer_orientation')
            import c_int32_t
            integer(c_int32_t), value :: v
        end subroutine set_printer_orientation$
        subroutine set_printer_orientation(v) bind(c, name='ofui_cw_set_printer_orientation')
            import c_int32_t
            integer(c_int32_t), value :: v
        end subroutine set_printer_orientation
        subroutine printer_dialog_options$(a1, a2, a3, a4, a5, a6, a7, a8, a9) bind(c, name='ofui_cw_printer_dialog_options')
            import c_int32_t
            integer(c_int32_t), value :: a1
            integer(c_int32_t), value :: a2
            integer(c_int32_t), value :: a3
            integer(c_int32_t), value :: a4
            integer(c_int32_t), value :: a5
            integer(c_int32_t), value :: a6
            integer(c_int32_t), value :: a7
            integer(c_int32_t), value :: a8
            integer(c_int32_t), value :: a9
        end subroutine printer_dialog_options$
        subroutine printer_dialog_options(a1, a2, a3, a4, a5, a6, a7, a8, a9) bind(c, name='ofui_cw_printer_dialog_options')
            import c_int32_t
            integer(c_int32_t), value :: a1
            integer(c_int32_t), value :: a2
            integer(c_int32_t), value :: a3
            integer(c_int32_t), value :: a4
            integer(c_int32_t), value :: a5
            integer(c_int32_t), value :: a6
            integer(c_int32_t), value :: a7
            integer(c_int32_t), value :: a8
            integer(c_int32_t), value :: a9
        end subroutine printer_dialog_options
        integer(c_int32_t) function open_metafile$(h) bind(c, name='ofui_cw_open_metafile')
            import c_int32_t
            integer(c_int32_t), value :: h
        end function open_metafile$
        integer(c_int32_t) function open_metafile(h) bind(c, name='ofui_cw_open_metafile')
            import c_int32_t
            integer(c_int32_t), value :: h
        end function open_metafile
        integer(c_int32_t) function close_metafile$(uid) bind(c, name='ofui_cw_close_metafile')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_metafile$
        integer(c_int32_t) function close_metafile(uid) bind(c, name='ofui_cw_close_metafile')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_metafile
        integer(c_int32_t) function open_svg$(fname, nx, ny) bind(c, name='ofui_cw_open_svg')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: nx
            integer(c_int32_t), value :: ny
        end function open_svg$
        integer(c_int32_t) function open_svg(fname, nx, ny) bind(c, name='ofui_cw_open_svg')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: nx
            integer(c_int32_t), value :: ny
        end function open_svg
        integer(c_int32_t) function open_svg1$(fname, nx, ny, uid) bind(c, name='ofui_cw_open_svg1')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: nx
            integer(c_int32_t), value :: ny
            integer(c_int32_t), value :: uid
        end function open_svg1$
        integer(c_int32_t) function open_svg1(fname, nx, ny, uid) bind(c, name='ofui_cw_open_svg1')
            import c_char, c_int32_t
            character(len=*, kind=c_char), intent(in) :: fname
            integer(c_int32_t), value :: nx
            integer(c_int32_t), value :: ny
            integer(c_int32_t), value :: uid
        end function open_svg1
        integer(c_int32_t) function close_svg$(uid) bind(c, name='ofui_cw_close_svg')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_svg$
        integer(c_int32_t) function close_svg(uid) bind(c, name='ofui_cw_close_svg')
            import c_int32_t
            integer(c_int32_t), value :: uid
        end function close_svg
    end interface

    interface add_menu_item$
        procedure c_ofui_cw_add_menu_item
        module procedure cw_add_menu_item_cb
    end interface
    interface add_menu_item
        procedure c_ofui_cw_add_menu_item
        module procedure cw_add_menu_item_cb
    end interface
    interface add_accelerator$
        procedure c_ofui_cw_add_accelerator
        module procedure cw_add_accelerator_cb
    end interface
    interface add_accelerator
        procedure c_ofui_cw_add_accelerator
        module procedure cw_add_accelerator_cb
    end interface
    interface add_cursor_monitor$
        procedure c_ofui_cw_add_cursor_monitor
        module procedure cw_add_cursor_monitor_cb
    end interface
    interface add_cursor_monitor
        procedure c_ofui_cw_add_cursor_monitor
        module procedure cw_add_cursor_monitor_cb
    end interface
    interface add_focus_monitor$
        procedure c_ofui_cw_add_focus_monitor
        module procedure cw_add_focus_monitor_cb
    end interface
    interface add_focus_monitor
        procedure c_ofui_cw_add_focus_monitor
        module procedure cw_add_focus_monitor_cb
    end interface
    interface add_keyboard_monitor$
        procedure c_ofui_cw_add_keyboard_monitor
        module procedure cw_add_keyboard_monitor_cb
    end interface
    interface add_keyboard_monitor
        procedure c_ofui_cw_add_keyboard_monitor
        module procedure cw_add_keyboard_monitor_cb
    end interface
    interface winop_fun$
        procedure c_ofui_cw_winop_fun
        module procedure cw_winop_fun_f95
    end interface
    interface winop_fun
        procedure c_ofui_cw_winop_fun
        module procedure cw_winop_fun_f95
    end interface
    interface find_file$
        procedure c_ofui_cw_find_file
        module procedure cw_find_file_cb
    end interface
    interface find_file
        procedure c_ofui_cw_find_file
        module procedure cw_find_file_cb
    end interface
    interface set_timer$
        procedure c_ofui_cw_set_timer
        module procedure cw_set_timer_cb
    end interface
    interface set_timer
        procedure c_ofui_cw_set_timer
        module procedure cw_set_timer_cb
    end interface
    interface kill_timer$
        procedure c_ofui_cw_kill_timer
        module procedure cw_kill_timer_cb
    end interface
    interface kill_timer
        procedure c_ofui_cw_kill_timer
        module procedure cw_kill_timer_cb
    end interface
    interface print_graphics$
        procedure c_ofui_cw_print_graphics
        module procedure cw_print_graphics_cb
    end interface
    interface print_graphics
        procedure c_ofui_cw_print_graphics
        module procedure cw_print_graphics_cb
    end interface

contains
    type(cw_callback_t) function cw_cb(fn)
        procedure(cw_cb_noarg_i) :: fn
        cw_cb%magic = OFUI_CB_MAGIC
        cw_cb%sig = OFUI_CB_SIG_NOARG
        cw_cb%slot_id = 0_c_int32_t
        cw_cb%fn_ptr = c_funloc(fn)
    end function cw_cb

    type(cw_callback_t) function cw_cb_int(fn)
        procedure(cw_cb_int_i) :: fn
        cw_cb_int%magic = OFUI_CB_MAGIC
        cw_cb_int%sig = OFUI_CB_SIG_INT
        cw_cb_int%slot_id = 0_c_int32_t
        cw_cb_int%fn_ptr = c_funloc(fn)
    end function cw_cb_int

    integer(c_int32_t) function cw_f95_trampoline(slot_id) bind(c)
        integer(c_int32_t), value :: slot_id
        integer :: idx
        idx = int(slot_id)
        cw_f95_trampoline = int(g_f95_slots(idx)%fn(), c_int32_t)
    end function cw_f95_trampoline

    type(cw_callback_t) function cw_cb_f95(fn)
        procedure(cw_f95_noarg_i) :: fn
        g_f95_next = mod(g_f95_next, OFUI_F95_CB_MAX) + 1
        g_f95_slots(g_f95_next)%fn => fn
        cw_cb_f95%magic = OFUI_CB_MAGIC
        cw_cb_f95%sig = OFUI_CB_SIG_SLOT
        cw_cb_f95%slot_id = int(g_f95_next, c_int32_t)
        cw_cb_f95%fn_ptr = c_funloc(cw_f95_trampoline)
    end function cw_cb_f95

    integer(c_int32_t) function cw_f95_direct_trampoline() bind(c)
        cw_f95_direct_trampoline = int(g_f95_slots(g_f95_direct_slot)%fn(), c_int32_t)
    end function cw_f95_direct_trampoline

    real(c_double) function cw_f95_rfun_trampoline(x) bind(c)
        real(c_double), value :: x
        real(kind=8) :: xv
        xv = real(x, kind=8)
        cw_f95_rfun_trampoline = real(g_f95_rfun_slot%fn(xv), c_double)
    end function cw_f95_rfun_trampoline

    type(cw_rfun_t) function cw_rfun_f95(fn)
        procedure(cw_f95_real_fn_i) :: fn
        g_f95_rfun_slot%fn => fn
        cw_rfun_f95%slot_id = 1
    end function cw_rfun_f95

    subroutine cw_add_menu_item_cb(hwnd, name, enable, check, cb)
        integer(c_int64_t), value :: hwnd
        character(len=*), intent(in) :: name
        integer(c_int32_t), value :: enable, check
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        call c_ofui_cw_add_menu_item(hwnd, name, enable, check, cw_f95_direct_trampoline)
    end subroutine cw_add_menu_item_cb

    subroutine cw_add_accelerator_cb(hwnd, key, cb)
        integer(c_int64_t), value :: hwnd
        character(len=*), intent(in) :: key
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        call c_ofui_cw_add_accelerator(hwnd, key, cw_f95_direct_trampoline)
    end subroutine cw_add_accelerator_cb

    subroutine cw_add_cursor_monitor_cb(cb)
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        call c_ofui_cw_add_cursor_monitor(cw_f95_direct_trampoline)
    end subroutine cw_add_cursor_monitor_cb

    subroutine cw_add_focus_monitor_cb(cb)
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        call c_ofui_cw_add_focus_monitor(cw_f95_direct_trampoline)
    end subroutine cw_add_focus_monitor_cb

    subroutine cw_add_keyboard_monitor_cb(cb)
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        call c_ofui_cw_add_keyboard_monitor(cw_f95_direct_trampoline)
    end subroutine cw_add_keyboard_monitor_cb

    subroutine cw_winop_fun_f95(fmt, fun)
        character(len=*), intent(in) :: fmt
        type(cw_rfun_t), intent(in) :: fun
        if (fun%slot_id > 0) call c_ofui_cw_winop_fun(fmt, cw_f95_rfun_trampoline)
    end subroutine cw_winop_fun_f95

    integer(c_int32_t) function cw_find_file_cb(dir, fname, cb)
        character(len=*), intent(in) :: dir, fname
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        cw_find_file_cb = c_ofui_cw_find_file(dir, fname, cw_f95_direct_trampoline)
    end function cw_find_file_cb

    subroutine cw_set_timer_cb(hwnd, interval, cb)
        integer(c_int64_t), value :: hwnd
        real(c_double), value :: interval
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        call c_ofui_cw_set_timer(hwnd, interval, cw_f95_direct_trampoline)
    end subroutine cw_set_timer_cb

    subroutine cw_kill_timer_cb(hwnd, cb)
        integer(c_int64_t), value :: hwnd
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        call c_ofui_cw_kill_timer(hwnd, cw_f95_direct_trampoline)
    end subroutine cw_kill_timer_cb

    integer(c_int32_t) function cw_print_graphics_cb(cb)
        type(cw_callback_t), intent(in) :: cb
        g_f95_direct_slot = int(cb%slot_id)
        cw_print_graphics_cb = c_ofui_cw_print_graphics(cw_f95_direct_trampoline)
    end function cw_print_graphics_cb

    function clearwin_string$(key) result(res)
        character(len=*), intent(in) :: key
        character(len=:), allocatable :: res
        character(len=256, kind=c_char) :: buf
        integer(c_int32_t) :: n
        n = c_ofui_cfi_clearwin_string_buf(key, buf)
        res = buf(1:n)
    end function clearwin_string$

    function clearwin_string(key) result(res)
        character(len=*), intent(in) :: key
        character(len=:), allocatable :: res
        character(len=256, kind=c_char) :: buf
        integer(c_int32_t) :: n
        n = c_ofui_cfi_clearwin_string_buf(key, buf)
        res = buf(1:n)
    end function clearwin_string
    logical function invalid_float$(val)
        real(c_float), value :: val
        invalid_float$ = (c_ofui_cw_invalid_float(val) /= 0_c_int32_t)
    end function invalid_float$
    logical function invalid_float(val)
        real(c_float), value :: val
        invalid_float = (c_ofui_cw_invalid_float(val) /= 0_c_int32_t)
    end function invalid_float
    logical function invalid_double$(val)
        real(c_double), value :: val
        invalid_double$ = (c_ofui_cw_invalid_double(val) /= 0_c_int32_t)
    end function invalid_double$
    logical function invalid_double(val)
        real(c_double), value :: val
        invalid_double = (c_ofui_cw_invalid_double(val) /= 0_c_int32_t)
    end function invalid_double
    logical function high_colour_mode$()
        high_colour_mode$ = (c_ofui_cw_high_colour_mode() /= 0_c_int32_t)
    end function high_colour_mode$
    logical function high_colour_mode()
        high_colour_mode = (c_ofui_cw_high_colour_mode() /= 0_c_int32_t)
    end function high_colour_mode
    logical function browse_for_folder1$(hwnd, instr, path, flags)
        integer(c_int64_t), value :: hwnd
        character(len=*, kind=c_char), intent(in) :: instr
        character(len=*, kind=c_char), intent(inout) :: path
        integer(c_int32_t), value :: flags
        browse_for_folder1$ = (c_ofui_cw_browse_for_folder1(hwnd, instr, path, flags) /= 0_c_int32_t)
    end function browse_for_folder1$
    logical function browse_for_folder1(hwnd, instr, path, flags)
        integer(c_int64_t), value :: hwnd
        character(len=*, kind=c_char), intent(in) :: instr
        character(len=*, kind=c_char), intent(inout) :: path
        integer(c_int32_t), value :: flags
        browse_for_folder1 = (c_ofui_cw_browse_for_folder1(hwnd, instr, path, flags) /= 0_c_int32_t)
    end function browse_for_folder1
    integer function winio$(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64)
        character(len=*), intent(in) :: fmt
        type(*), dimension(..), optional :: &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64
        winio$ = int(c_ofui_cfi_winio(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64))
    end function winio$
    integer function winio(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64)
        character(len=*), intent(in) :: fmt
        type(*), dimension(..), optional :: &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64
        winio = int(c_ofui_cfi_winio(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64))
    end function winio
    subroutine winop$(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64)
        character(len=*), intent(in) :: fmt
        type(*), dimension(..), optional :: &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64
        call c_ofui_cfi_winop(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64)
    end subroutine winop$
    subroutine winop(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64)
        character(len=*), intent(in) :: fmt
        type(*), dimension(..), optional :: &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64
        call c_ofui_cfi_winop(fmt, &
        a01, a02, a03, a04, a05, a06, a07, a08, &
        a09, a10, a11, a12, a13, a14, a15, a16, &
        a17, a18, a19, a20, a21, a22, a23, a24, &
        a25, a26, a27, a28, a29, a30, a31, a32, &
        a33, a34, a35, a36, a37, a38, a39, a40, &
        a41, a42, a43, a44, a45, a46, a47, a48, &
        a49, a50, a51, a52, a53, a54, a55, a56, &
        a57, a58, a59, a60, a61, a62, a63, a64)
    end subroutine winop
end module clrwin

module clearwin
    use clrwin
end module clearwin
