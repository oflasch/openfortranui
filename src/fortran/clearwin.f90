module clearwin
    use iso_c_binding, only: c_int32_t, c_int64_t, c_double, c_funptr, c_funloc, c_char
    implicit none
    private

    integer(c_int64_t), parameter :: OFUI_CB_MAGIC = int(z'4F46554943424B31', c_int64_t)
    integer(c_int32_t), parameter :: OFUI_CB_SIG_NOARG = 0_c_int32_t
    integer(c_int32_t), parameter :: OFUI_CB_SIG_INT   = 1_c_int32_t

    type, bind(c), public :: cw_callback_t
        integer(c_int64_t) :: magic
        integer(c_int32_t) :: sig
        integer(c_int32_t) :: reserved
        type(c_funptr)     :: fn_ptr
    end type cw_callback_t

    abstract interface
        integer(c_int32_t) function cw_cb_noarg_i() bind(c)
            import c_int32_t
        end function cw_cb_noarg_i

        integer(c_int32_t) function cw_cb_int_i(val) bind(c)
            import c_int32_t
            integer(c_int32_t), value :: val
        end function cw_cb_int_i
    end interface

    public :: cw_cb, cw_cb_int
    public :: winio$, winio
    public :: winop$, winop
    public :: window_update$, window_update
    public :: clearwin_info$, clearwin_info
    public :: clearwin_string$, clearwin_string
    public :: open_window$, open_window
    public :: close_window$, close_window
    public :: get_window_handle$, get_window_handle
    public :: set_window_text$, set_window_text
    public :: show_window$, show_window
    public :: enable_window$, enable_window
    public :: set_control_text$, set_control_text
    public :: get_control_text$, get_control_text
    public :: enable_control$, enable_control
    public :: set_focus$, set_focus
    public :: set_progress$, set_progress
    public :: set_slider_value$, set_slider_value
    public :: get_slider_value$, get_slider_value
    public :: list_add_item$, list_add_item
    public :: list_set_selection$, list_set_selection
    public :: list_get_selection$, list_get_selection
    public :: enable_menu_item$, enable_menu_item
    public :: check_menu_item$, check_menu_item
    public :: set_menu_text$, set_menu_text
    public :: popup_menu$, popup_menu
    public :: set_status_text$, set_status_text
    public :: set_tab$, set_tab
    public :: get_tab$, get_tab
    public :: grid_set_cell$, grid_set_cell
    public :: grid_get_cell$, grid_get_cell
    public :: tree_add_node$, tree_add_node
    public :: tree_expand$, tree_expand
    public :: message_box$, message_box
    public :: get_file_name$, get_file_name
    public :: get_filtered_file$, get_filtered_file
    public :: get_colour$, get_colour
    public :: copy_to_clipboard$, copy_to_clipboard
    public :: paste_from_clipboard$, paste_from_clipboard
    public :: set_timer$, set_timer
    public :: kill_timer$, kill_timer
    public :: play_sound$, play_sound
    public :: write_profile_string$, write_profile_string
    public :: get_profile_string$, get_profile_string
    public :: win_help$, win_help
    public :: clear_graphics$, clear_graphics
    public :: set_pen$, set_pen
    public :: set_brush$, set_brush
    public :: draw_line$, draw_line
    public :: draw_rectangle$, draw_rectangle
    public :: fill_rectangle$, fill_rectangle
    public :: draw_ellipse$, draw_ellipse
    public :: fill_ellipse$, fill_ellipse
    public :: draw_text$, draw_text
    public :: set_pixel$, set_pixel
    public :: get_pixel$, get_pixel
    public :: export_bitmap$, export_bitmap
    public :: import_bitmap$, import_bitmap
    public :: plot_xy$, plot_xy
    public :: plot_bar$, plot_bar
    public :: plot_hist$, plot_hist
    public :: plot_pie$, plot_pie
    public :: plot_polar$, plot_polar
    public :: plot_contour$, plot_contour
    public :: plot_surface$, plot_surface
    public :: gl_create$, gl_create
    public :: gl_make_current$, gl_make_current
    public :: gl_swap_buffers$, gl_swap_buffers
    public :: open_printer$, open_printer
    public :: new_page$, new_page
    public :: print_window$, print_window
    public :: print_graphics$, print_graphics
    public :: close_printer$, close_printer
    public :: open_metafile$, open_metafile
    public :: close_metafile$, close_metafile
    public :: play_metafile$, play_metafile
    public :: export_metafile$, export_metafile
    public :: send_message$, send_message
    public :: post_message$, post_message
    public :: create_activex$, create_activex
    public :: dde_connect$, dde_connect
    public :: dde_request$, dde_request
    public :: dde_poke$, dde_poke
    public :: dde_execute$, dde_execute
    public :: dde_disconnect$, dde_disconnect
    public :: reg_get_string$, reg_get_string
    public :: reg_set_string$, reg_set_string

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

        subroutine window_update$(target_var) bind(c, name='ofui_cfi_window_update')
            type(*), dimension(..), optional :: target_var
        end subroutine window_update$

        subroutine window_update(target_var) bind(c, name='ofui_cfi_window_update')
            type(*), dimension(..), optional :: target_var
        end subroutine window_update

        integer(c_int32_t) function clearwin_info$(key) bind(c, name='ofui_cfi_clearwin_info')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key
        end function clearwin_info$

        integer(c_int32_t) function clearwin_info(key) bind(c, name='ofui_cfi_clearwin_info')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key
        end function clearwin_info

        subroutine clearwin_string$(key, out_str) bind(c, name='ofui_cfi_clearwin_string')
            import c_char
            character(len=*, kind=c_char), intent(in) :: key
            character(len=*, kind=c_char), intent(out) :: out_str
        end subroutine clearwin_string$

        subroutine clearwin_string(key, out_str) bind(c, name='ofui_cfi_clearwin_string')
            import c_char
            character(len=*, kind=c_char), intent(in) :: key
            character(len=*, kind=c_char), intent(out) :: out_str
        end subroutine clearwin_string

        integer(c_int32_t) function open_window$(fmt) bind(c, name='ofui_cfi_open_window')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: fmt
        end function open_window$

        integer(c_int32_t) function open_window(fmt) bind(c, name='ofui_cfi_open_window')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: fmt
        end function open_window

        subroutine close_window$(win_id) bind(c, name='ofui_cfi_close_window')
            import c_int32_t
            integer(c_int32_t), value :: win_id
        end subroutine close_window$

        subroutine close_window(win_id) bind(c, name='ofui_cfi_close_window')
            import c_int32_t
            integer(c_int32_t), value :: win_id
        end subroutine close_window

        integer(c_int64_t) function get_window_handle$(win_id) bind(c, name='ofui_cfi_get_window_handle')
            import c_int32_t, c_int64_t
            integer(c_int32_t), value :: win_id
        end function get_window_handle$

        integer(c_int64_t) function get_window_handle(win_id) bind(c, name='ofui_cfi_get_window_handle')
            import c_int32_t, c_int64_t
            integer(c_int32_t), value :: win_id
        end function get_window_handle

        subroutine set_window_text$(win_id, text) bind(c, name='ofui_cfi_set_window_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: win_id
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_window_text$

        subroutine set_window_text(win_id, text) bind(c, name='ofui_cfi_set_window_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: win_id
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_window_text

        subroutine show_window$(win_id, visible) bind(c, name='ofui_cfi_show_window')
            import c_int32_t
            integer(c_int32_t), value :: win_id, visible
        end subroutine show_window$

        subroutine show_window(win_id, visible) bind(c, name='ofui_cfi_show_window')
            import c_int32_t
            integer(c_int32_t), value :: win_id, visible
        end subroutine show_window

        subroutine enable_window$(win_id, enabled) bind(c, name='ofui_cfi_enable_window')
            import c_int32_t
            integer(c_int32_t), value :: win_id, enabled
        end subroutine enable_window$

        subroutine enable_window(win_id, enabled) bind(c, name='ofui_cfi_enable_window')
            import c_int32_t
            integer(c_int32_t), value :: win_id, enabled
        end subroutine enable_window

        subroutine set_control_text$(ctrl_id, text) bind(c, name='ofui_cfi_set_control_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: ctrl_id
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_control_text$

        subroutine set_control_text(ctrl_id, text) bind(c, name='ofui_cfi_set_control_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: ctrl_id
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_control_text

        subroutine get_control_text$(ctrl_id, out_str) bind(c, name='ofui_cfi_get_control_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: ctrl_id
            character(len=*, kind=c_char), intent(out) :: out_str
        end subroutine get_control_text$

        subroutine get_control_text(ctrl_id, out_str) bind(c, name='ofui_cfi_get_control_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: ctrl_id
            character(len=*, kind=c_char), intent(out) :: out_str
        end subroutine get_control_text

        subroutine enable_control$(ctrl_id, enabled) bind(c, name='ofui_cfi_enable_control')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, enabled
        end subroutine enable_control$

        subroutine enable_control(ctrl_id, enabled) bind(c, name='ofui_cfi_enable_control')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, enabled
        end subroutine enable_control

        subroutine set_focus$(ctrl_id) bind(c, name='ofui_cfi_set_focus')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id
        end subroutine set_focus$

        subroutine set_focus(ctrl_id) bind(c, name='ofui_cfi_set_focus')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id
        end subroutine set_focus

        subroutine set_progress$(ctrl_id, val) bind(c, name='ofui_cfi_set_progress')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, val
        end subroutine set_progress$

        subroutine set_progress(ctrl_id, val) bind(c, name='ofui_cfi_set_progress')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, val
        end subroutine set_progress

        subroutine set_slider_value$(ctrl_id, val) bind(c, name='ofui_cfi_set_slider_value')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, val
        end subroutine set_slider_value$

        subroutine set_slider_value(ctrl_id, val) bind(c, name='ofui_cfi_set_slider_value')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, val
        end subroutine set_slider_value

        integer(c_int32_t) function get_slider_value$(ctrl_id) bind(c, name='ofui_cfi_get_slider_value')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id
        end function get_slider_value$

        integer(c_int32_t) function get_slider_value(ctrl_id) bind(c, name='ofui_cfi_get_slider_value')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id
        end function get_slider_value

        subroutine list_add_item$(ctrl_id, item) bind(c, name='ofui_cfi_list_add_item')
            import c_int32_t, c_char
            integer(c_int32_t), value :: ctrl_id
            character(len=*, kind=c_char), intent(in) :: item
        end subroutine list_add_item$

        subroutine list_add_item(ctrl_id, item) bind(c, name='ofui_cfi_list_add_item')
            import c_int32_t, c_char
            integer(c_int32_t), value :: ctrl_id
            character(len=*, kind=c_char), intent(in) :: item
        end subroutine list_add_item

        subroutine list_set_selection$(ctrl_id, idx) bind(c, name='ofui_cfi_list_set_selection')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, idx
        end subroutine list_set_selection$

        subroutine list_set_selection(ctrl_id, idx) bind(c, name='ofui_cfi_list_set_selection')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id, idx
        end subroutine list_set_selection

        integer(c_int32_t) function list_get_selection$(ctrl_id) bind(c, name='ofui_cfi_list_get_selection')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id
        end function list_get_selection$

        integer(c_int32_t) function list_get_selection(ctrl_id) bind(c, name='ofui_cfi_list_get_selection')
            import c_int32_t
            integer(c_int32_t), value :: ctrl_id
        end function list_get_selection

        subroutine enable_menu_item$(item_id, enabled) bind(c, name='ofui_cfi_enable_menu_item')
            import c_int32_t
            integer(c_int32_t), value :: item_id, enabled
        end subroutine enable_menu_item$

        subroutine enable_menu_item(item_id, enabled) bind(c, name='ofui_cfi_enable_menu_item')
            import c_int32_t
            integer(c_int32_t), value :: item_id, enabled
        end subroutine enable_menu_item

        subroutine check_menu_item$(item_id, checked) bind(c, name='ofui_cfi_check_menu_item')
            import c_int32_t
            integer(c_int32_t), value :: item_id, checked
        end subroutine check_menu_item$

        subroutine check_menu_item(item_id, checked) bind(c, name='ofui_cfi_check_menu_item')
            import c_int32_t
            integer(c_int32_t), value :: item_id, checked
        end subroutine check_menu_item

        subroutine set_menu_text$(item_id, text) bind(c, name='ofui_cfi_set_menu_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: item_id
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_menu_text$

        subroutine set_menu_text(item_id, text) bind(c, name='ofui_cfi_set_menu_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: item_id
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_menu_text

        subroutine popup_menu$(x, y) bind(c, name='ofui_cfi_popup_menu')
            import c_int32_t
            integer(c_int32_t), value :: x, y
        end subroutine popup_menu$

        subroutine popup_menu(x, y) bind(c, name='ofui_cfi_popup_menu')
            import c_int32_t
            integer(c_int32_t), value :: x, y
        end subroutine popup_menu

        subroutine set_status_text$(pane_idx, text) bind(c, name='ofui_cfi_set_status_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: pane_idx
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_status_text$

        subroutine set_status_text(pane_idx, text) bind(c, name='ofui_cfi_set_status_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: pane_idx
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine set_status_text

        subroutine set_tab$(tab_idx) bind(c, name='ofui_cfi_set_tab')
            import c_int32_t
            integer(c_int32_t), value :: tab_idx
        end subroutine set_tab$

        subroutine set_tab(tab_idx) bind(c, name='ofui_cfi_set_tab')
            import c_int32_t
            integer(c_int32_t), value :: tab_idx
        end subroutine set_tab

        integer(c_int32_t) function get_tab$() bind(c, name='ofui_cfi_get_tab')
            import c_int32_t
        end function get_tab$

        integer(c_int32_t) function get_tab() bind(c, name='ofui_cfi_get_tab')
            import c_int32_t
        end function get_tab

        subroutine grid_set_cell$(row, col, text) bind(c, name='ofui_cfi_grid_set_cell')
            import c_int32_t, c_char
            integer(c_int32_t), value :: row, col
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine grid_set_cell$

        subroutine grid_set_cell(row, col, text) bind(c, name='ofui_cfi_grid_set_cell')
            import c_int32_t, c_char
            integer(c_int32_t), value :: row, col
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine grid_set_cell

        subroutine grid_get_cell$(row, col, out_str) bind(c, name='ofui_cfi_grid_get_cell')
            import c_int32_t, c_char
            integer(c_int32_t), value :: row, col
            character(len=*, kind=c_char), intent(out) :: out_str
        end subroutine grid_get_cell$

        subroutine grid_get_cell(row, col, out_str) bind(c, name='ofui_cfi_grid_get_cell')
            import c_int32_t, c_char
            integer(c_int32_t), value :: row, col
            character(len=*, kind=c_char), intent(out) :: out_str
        end subroutine grid_get_cell

        integer(c_int32_t) function tree_add_node$(parent_id, label) bind(c, name='ofui_cfi_tree_add_node')
            import c_int32_t, c_char
            integer(c_int32_t), value :: parent_id
            character(len=*, kind=c_char), intent(in) :: label
        end function tree_add_node$

        integer(c_int32_t) function tree_add_node(parent_id, label) bind(c, name='ofui_cfi_tree_add_node')
            import c_int32_t, c_char
            integer(c_int32_t), value :: parent_id
            character(len=*, kind=c_char), intent(in) :: label
        end function tree_add_node

        subroutine tree_expand$(node_id, expanded) bind(c, name='ofui_cfi_tree_expand')
            import c_int32_t
            integer(c_int32_t), value :: node_id, expanded
        end subroutine tree_expand$

        subroutine tree_expand(node_id, expanded) bind(c, name='ofui_cfi_tree_expand')
            import c_int32_t
            integer(c_int32_t), value :: node_id, expanded
        end subroutine tree_expand

        integer(c_int32_t) function message_box$(title, body, style) bind(c, name='ofui_cfi_message_box')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: title, body
            integer(c_int32_t), value :: style
        end function message_box$

        integer(c_int32_t) function message_box(title, body, style) bind(c, name='ofui_cfi_message_box')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: title, body
            integer(c_int32_t), value :: style
        end function message_box

        subroutine get_file_name$(title, out_path) bind(c, name='ofui_cfi_get_file_name')
            import c_char
            character(len=*, kind=c_char), intent(in) :: title
            character(len=*, kind=c_char), intent(out) :: out_path
        end subroutine get_file_name$

        subroutine get_file_name(title, out_path) bind(c, name='ofui_cfi_get_file_name')
            import c_char
            character(len=*, kind=c_char), intent(in) :: title
            character(len=*, kind=c_char), intent(out) :: out_path
        end subroutine get_file_name

        subroutine get_filtered_file$(title, filter, out_path) bind(c, name='ofui_cfi_get_filtered_file')
            import c_char
            character(len=*, kind=c_char), intent(in) :: title, filter
            character(len=*, kind=c_char), intent(out) :: out_path
        end subroutine get_filtered_file$

        subroutine get_filtered_file(title, filter, out_path) bind(c, name='ofui_cfi_get_filtered_file')
            import c_char
            character(len=*, kind=c_char), intent(in) :: title, filter
            character(len=*, kind=c_char), intent(out) :: out_path
        end subroutine get_filtered_file

        integer(c_int32_t) function get_colour$(initial_rgb) bind(c, name='ofui_cfi_get_colour')
            import c_int32_t
            integer(c_int32_t), value :: initial_rgb
        end function get_colour$

        integer(c_int32_t) function get_colour(initial_rgb) bind(c, name='ofui_cfi_get_colour')
            import c_int32_t
            integer(c_int32_t), value :: initial_rgb
        end function get_colour

        subroutine copy_to_clipboard$(text) bind(c, name='ofui_cfi_copy_clipboard')
            import c_char
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine copy_to_clipboard$

        subroutine copy_to_clipboard(text) bind(c, name='ofui_cfi_copy_clipboard')
            import c_char
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine copy_to_clipboard

        subroutine paste_from_clipboard$(out_text) bind(c, name='ofui_cfi_paste_clipboard')
            import c_char
            character(len=*, kind=c_char), intent(out) :: out_text
        end subroutine paste_from_clipboard$

        subroutine paste_from_clipboard(out_text) bind(c, name='ofui_cfi_paste_clipboard')
            import c_char
            character(len=*, kind=c_char), intent(out) :: out_text
        end subroutine paste_from_clipboard

        subroutine set_timer$(id, interval_ms) bind(c, name='ofui_cfi_set_timer')
            import c_int32_t
            integer(c_int32_t), value :: id, interval_ms
        end subroutine set_timer$

        subroutine set_timer(id, interval_ms) bind(c, name='ofui_cfi_set_timer')
            import c_int32_t
            integer(c_int32_t), value :: id, interval_ms
        end subroutine set_timer

        subroutine kill_timer$(id) bind(c, name='ofui_cfi_kill_timer')
            import c_int32_t
            integer(c_int32_t), value :: id
        end subroutine kill_timer$

        subroutine kill_timer(id) bind(c, name='ofui_cfi_kill_timer')
            import c_int32_t
            integer(c_int32_t), value :: id
        end subroutine kill_timer

        subroutine play_sound$(name) bind(c, name='ofui_cfi_play_sound')
            import c_char
            character(len=*, kind=c_char), intent(in) :: name
        end subroutine play_sound$

        subroutine play_sound(name) bind(c, name='ofui_cfi_play_sound')
            import c_char
            character(len=*, kind=c_char), intent(in) :: name
        end subroutine play_sound

        subroutine write_profile_string$(sec, key, val) bind(c, name='ofui_cfi_write_profile')
            import c_char
            character(len=*, kind=c_char), intent(in) :: sec, key, val
        end subroutine write_profile_string$

        subroutine write_profile_string(sec, key, val) bind(c, name='ofui_cfi_write_profile')
            import c_char
            character(len=*, kind=c_char), intent(in) :: sec, key, val
        end subroutine write_profile_string

        subroutine get_profile_string$(sec, key, def_val, out_val) bind(c, name='ofui_cfi_get_profile')
            import c_char
            character(len=*, kind=c_char), intent(in) :: sec, key, def_val
            character(len=*, kind=c_char), intent(out) :: out_val
        end subroutine get_profile_string$

        subroutine get_profile_string(sec, key, def_val, out_val) bind(c, name='ofui_cfi_get_profile')
            import c_char
            character(len=*, kind=c_char), intent(in) :: sec, key, def_val
            character(len=*, kind=c_char), intent(out) :: out_val
        end subroutine get_profile_string

        subroutine win_help$(doc, topic) bind(c, name='ofui_cfi_win_help')
            import c_char
            character(len=*, kind=c_char), intent(in) :: doc, topic
        end subroutine win_help$

        subroutine win_help(doc, topic) bind(c, name='ofui_cfi_win_help')
            import c_char
            character(len=*, kind=c_char), intent(in) :: doc, topic
        end subroutine win_help

        subroutine clear_graphics$(r, g, b) bind(c, name='ofui_cfi_clear_graphics')
            import c_int32_t
            integer(c_int32_t), value :: r, g, b
        end subroutine clear_graphics$

        subroutine clear_graphics(r, g, b) bind(c, name='ofui_cfi_clear_graphics')
            import c_int32_t
            integer(c_int32_t), value :: r, g, b
        end subroutine clear_graphics

        subroutine set_pen$(r, g, b, width) bind(c, name='ofui_cfi_set_pen')
            import c_int32_t
            integer(c_int32_t), value :: r, g, b, width
        end subroutine set_pen$

        subroutine set_pen(r, g, b, width) bind(c, name='ofui_cfi_set_pen')
            import c_int32_t
            integer(c_int32_t), value :: r, g, b, width
        end subroutine set_pen

        subroutine set_brush$(r, g, b) bind(c, name='ofui_cfi_set_brush')
            import c_int32_t
            integer(c_int32_t), value :: r, g, b
        end subroutine set_brush$

        subroutine set_brush(r, g, b) bind(c, name='ofui_cfi_set_brush')
            import c_int32_t
            integer(c_int32_t), value :: r, g, b
        end subroutine set_brush

        subroutine draw_line$(x0, y0, x1, y1) bind(c, name='ofui_cfi_draw_line')
            import c_int32_t
            integer(c_int32_t), value :: x0, y0, x1, y1
        end subroutine draw_line$

        subroutine draw_line(x0, y0, x1, y1) bind(c, name='ofui_cfi_draw_line')
            import c_int32_t
            integer(c_int32_t), value :: x0, y0, x1, y1
        end subroutine draw_line

        subroutine draw_rectangle$(x, y, w, h) bind(c, name='ofui_cfi_draw_rect')
            import c_int32_t
            integer(c_int32_t), value :: x, y, w, h
        end subroutine draw_rectangle$

        subroutine draw_rectangle(x, y, w, h) bind(c, name='ofui_cfi_draw_rect')
            import c_int32_t
            integer(c_int32_t), value :: x, y, w, h
        end subroutine draw_rectangle

        subroutine fill_rectangle$(x, y, w, h) bind(c, name='ofui_cfi_fill_rect')
            import c_int32_t
            integer(c_int32_t), value :: x, y, w, h
        end subroutine fill_rectangle$

        subroutine fill_rectangle(x, y, w, h) bind(c, name='ofui_cfi_fill_rect')
            import c_int32_t
            integer(c_int32_t), value :: x, y, w, h
        end subroutine fill_rectangle

        subroutine draw_ellipse$(cx, cy, rx, ry) bind(c, name='ofui_cfi_draw_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: cx, cy, rx, ry
        end subroutine draw_ellipse$

        subroutine draw_ellipse(cx, cy, rx, ry) bind(c, name='ofui_cfi_draw_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: cx, cy, rx, ry
        end subroutine draw_ellipse

        subroutine fill_ellipse$(cx, cy, rx, ry) bind(c, name='ofui_cfi_fill_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: cx, cy, rx, ry
        end subroutine fill_ellipse$

        subroutine fill_ellipse(cx, cy, rx, ry) bind(c, name='ofui_cfi_fill_ellipse')
            import c_int32_t
            integer(c_int32_t), value :: cx, cy, rx, ry
        end subroutine fill_ellipse

        subroutine draw_text$(x, y, text) bind(c, name='ofui_cfi_draw_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: x, y
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine draw_text$

        subroutine draw_text(x, y, text) bind(c, name='ofui_cfi_draw_text')
            import c_int32_t, c_char
            integer(c_int32_t), value :: x, y
            character(len=*, kind=c_char), intent(in) :: text
        end subroutine draw_text

        subroutine set_pixel$(x, y, r, g, b) bind(c, name='ofui_cfi_set_pixel')
            import c_int32_t
            integer(c_int32_t), value :: x, y, r, g, b
        end subroutine set_pixel$

        subroutine set_pixel(x, y, r, g, b) bind(c, name='ofui_cfi_set_pixel')
            import c_int32_t
            integer(c_int32_t), value :: x, y, r, g, b
        end subroutine set_pixel

        integer(c_int32_t) function get_pixel$(x, y) bind(c, name='ofui_cfi_get_pixel')
            import c_int32_t
            integer(c_int32_t), value :: x, y
        end function get_pixel$

        integer(c_int32_t) function get_pixel(x, y) bind(c, name='ofui_cfi_get_pixel')
            import c_int32_t
            integer(c_int32_t), value :: x, y
        end function get_pixel

        integer(c_int32_t) function export_bitmap$(path) bind(c, name='ofui_cfi_export_bitmap')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: path
        end function export_bitmap$

        integer(c_int32_t) function export_bitmap(path) bind(c, name='ofui_cfi_export_bitmap')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: path
        end function export_bitmap

        integer(c_int32_t) function import_bitmap$(path) bind(c, name='ofui_cfi_import_bitmap')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: path
        end function import_bitmap$

        integer(c_int32_t) function import_bitmap(path) bind(c, name='ofui_cfi_import_bitmap')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: path
        end function import_bitmap

        integer(c_int32_t) function plot_xy$(x, y, n) bind(c, name='ofui_cfi_plot_xy')
            import c_int32_t, c_double
            real(c_double), intent(in) :: x(*), y(*)
            integer(c_int32_t), value :: n
        end function plot_xy$

        integer(c_int32_t) function plot_xy(x, y, n) bind(c, name='ofui_cfi_plot_xy')
            import c_int32_t, c_double
            real(c_double), intent(in) :: x(*), y(*)
            integer(c_int32_t), value :: n
        end function plot_xy

        integer(c_int32_t) function plot_bar$(vals, n) bind(c, name='ofui_cfi_plot_bar')
            import c_int32_t, c_double
            real(c_double), intent(in) :: vals(*)
            integer(c_int32_t), value :: n
        end function plot_bar$

        integer(c_int32_t) function plot_bar(vals, n) bind(c, name='ofui_cfi_plot_bar')
            import c_int32_t, c_double
            real(c_double), intent(in) :: vals(*)
            integer(c_int32_t), value :: n
        end function plot_bar

        integer(c_int32_t) function plot_hist$(samples, n) bind(c, name='ofui_cfi_plot_hist')
            import c_int32_t, c_double
            real(c_double), intent(in) :: samples(*)
            integer(c_int32_t), value :: n
        end function plot_hist$

        integer(c_int32_t) function plot_hist(samples, n) bind(c, name='ofui_cfi_plot_hist')
            import c_int32_t, c_double
            real(c_double), intent(in) :: samples(*)
            integer(c_int32_t), value :: n
        end function plot_hist

        integer(c_int32_t) function plot_pie$(vals, n) bind(c, name='ofui_cfi_plot_pie')
            import c_int32_t, c_double
            real(c_double), intent(in) :: vals(*)
            integer(c_int32_t), value :: n
        end function plot_pie$

        integer(c_int32_t) function plot_pie(vals, n) bind(c, name='ofui_cfi_plot_pie')
            import c_int32_t, c_double
            real(c_double), intent(in) :: vals(*)
            integer(c_int32_t), value :: n
        end function plot_pie

        integer(c_int32_t) function plot_polar$(theta, rad, n) bind(c, name='ofui_cfi_plot_polar')
            import c_int32_t, c_double
            real(c_double), intent(in) :: theta(*), rad(*)
            integer(c_int32_t), value :: n
        end function plot_polar$

        integer(c_int32_t) function plot_polar(theta, rad, n) bind(c, name='ofui_cfi_plot_polar')
            import c_int32_t, c_double
            real(c_double), intent(in) :: theta(*), rad(*)
            integer(c_int32_t), value :: n
        end function plot_polar

        integer(c_int32_t) function plot_contour$(z, nx, ny, nlevels) bind(c, name='ofui_cfi_plot_contour')
            import c_int32_t, c_double
            real(c_double), intent(in) :: z(*)
            integer(c_int32_t), value :: nx, ny, nlevels
        end function plot_contour$

        integer(c_int32_t) function plot_contour(z, nx, ny, nlevels) bind(c, name='ofui_cfi_plot_contour')
            import c_int32_t, c_double
            real(c_double), intent(in) :: z(*)
            integer(c_int32_t), value :: nx, ny, nlevels
        end function plot_contour

        integer(c_int32_t) function plot_surface$(z, nx, ny) bind(c, name='ofui_cfi_plot_surface')
            import c_int32_t, c_double
            real(c_double), intent(in) :: z(*)
            integer(c_int32_t), value :: nx, ny
        end function plot_surface$

        integer(c_int32_t) function plot_surface(z, nx, ny) bind(c, name='ofui_cfi_plot_surface')
            import c_int32_t, c_double
            real(c_double), intent(in) :: z(*)
            integer(c_int32_t), value :: nx, ny
        end function plot_surface

        integer(c_int32_t) function gl_create$(w, h) bind(c, name='ofui_cfi_gl_create')
            import c_int32_t
            integer(c_int32_t), value :: w, h
        end function gl_create$

        integer(c_int32_t) function gl_create(w, h) bind(c, name='ofui_cfi_gl_create')
            import c_int32_t
            integer(c_int32_t), value :: w, h
        end function gl_create

        integer(c_int32_t) function gl_make_current$() bind(c, name='ofui_cfi_gl_make_current')
            import c_int32_t
        end function gl_make_current$

        integer(c_int32_t) function gl_make_current() bind(c, name='ofui_cfi_gl_make_current')
            import c_int32_t
        end function gl_make_current

        integer(c_int32_t) function gl_swap_buffers$() bind(c, name='ofui_cfi_gl_swap_buffers')
            import c_int32_t
        end function gl_swap_buffers$

        integer(c_int32_t) function gl_swap_buffers() bind(c, name='ofui_cfi_gl_swap_buffers')
            import c_int32_t
        end function gl_swap_buffers

        integer(c_int32_t) function open_printer$(job_name) bind(c, name='ofui_cfi_open_printer')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: job_name
        end function open_printer$

        integer(c_int32_t) function open_printer(job_name) bind(c, name='ofui_cfi_open_printer')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: job_name
        end function open_printer

        integer(c_int32_t) function new_page$() bind(c, name='ofui_cfi_new_page')
            import c_int32_t
        end function new_page$

        integer(c_int32_t) function new_page() bind(c, name='ofui_cfi_new_page')
            import c_int32_t
        end function new_page

        integer(c_int32_t) function print_window$(wid) bind(c, name='ofui_cfi_print_window')
            import c_int32_t
            integer(c_int32_t), value :: wid
        end function print_window$

        integer(c_int32_t) function print_window(wid) bind(c, name='ofui_cfi_print_window')
            import c_int32_t
            integer(c_int32_t), value :: wid
        end function print_window

        integer(c_int32_t) function print_graphics$() bind(c, name='ofui_cfi_print_graphics')
            import c_int32_t
        end function print_graphics$

        integer(c_int32_t) function print_graphics() bind(c, name='ofui_cfi_print_graphics')
            import c_int32_t
        end function print_graphics

        integer(c_int32_t) function close_printer$() bind(c, name='ofui_cfi_close_printer')
            import c_int32_t
        end function close_printer$

        integer(c_int32_t) function close_printer() bind(c, name='ofui_cfi_close_printer')
            import c_int32_t
        end function close_printer

        integer(c_int32_t) function open_metafile$(w, h) bind(c, name='ofui_cfi_open_metafile')
            import c_int32_t
            integer(c_int32_t), value :: w, h
        end function open_metafile$

        integer(c_int32_t) function open_metafile(w, h) bind(c, name='ofui_cfi_open_metafile')
            import c_int32_t
            integer(c_int32_t), value :: w, h
        end function open_metafile

        integer(c_int32_t) function close_metafile$() bind(c, name='ofui_cfi_close_metafile')
            import c_int32_t
        end function close_metafile$

        integer(c_int32_t) function close_metafile() bind(c, name='ofui_cfi_close_metafile')
            import c_int32_t
        end function close_metafile

        integer(c_int32_t) function play_metafile$() bind(c, name='ofui_cfi_play_metafile')
            import c_int32_t
        end function play_metafile$

        integer(c_int32_t) function play_metafile() bind(c, name='ofui_cfi_play_metafile')
            import c_int32_t
        end function play_metafile

        integer(c_int32_t) function export_metafile$(path) bind(c, name='ofui_cfi_export_metafile')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: path
        end function export_metafile$

        integer(c_int32_t) function export_metafile(path) bind(c, name='ofui_cfi_export_metafile')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: path
        end function export_metafile

        integer(c_int32_t) function send_message$(hwnd, msg, wp, lp) bind(c, name='ofui_cfi_send_message')
            import c_int32_t
            integer(c_int32_t), value :: hwnd, msg, wp, lp
        end function send_message$

        integer(c_int32_t) function send_message(hwnd, msg, wp, lp) bind(c, name='ofui_cfi_send_message')
            import c_int32_t
            integer(c_int32_t), value :: hwnd, msg, wp, lp
        end function send_message

        integer(c_int32_t) function post_message$(hwnd, msg, wp, lp) bind(c, name='ofui_cfi_post_message')
            import c_int32_t
            integer(c_int32_t), value :: hwnd, msg, wp, lp
        end function post_message$

        integer(c_int32_t) function post_message(hwnd, msg, wp, lp) bind(c, name='ofui_cfi_post_message')
            import c_int32_t
            integer(c_int32_t), value :: hwnd, msg, wp, lp
        end function post_message

        integer(c_int32_t) function create_activex$(prog_id, w, h) bind(c, name='ofui_cfi_create_activex')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: prog_id
            integer(c_int32_t), value :: w, h
        end function create_activex$

        integer(c_int32_t) function create_activex(prog_id, w, h) bind(c, name='ofui_cfi_create_activex')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: prog_id
            integer(c_int32_t), value :: w, h
        end function create_activex

        integer(c_int32_t) function dde_connect$(service, topic) bind(c, name='ofui_cfi_dde_connect')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: service, topic
        end function dde_connect$

        integer(c_int32_t) function dde_connect(service, topic) bind(c, name='ofui_cfi_dde_connect')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: service, topic
        end function dde_connect

        integer(c_int32_t) function dde_request$(conv, item, out_val) bind(c, name='ofui_cfi_dde_request')
            import c_int32_t, c_char
            integer(c_int32_t), value :: conv
            character(len=*, kind=c_char), intent(in) :: item
            character(len=*, kind=c_char), intent(out) :: out_val
        end function dde_request$

        integer(c_int32_t) function dde_request(conv, item, out_val) bind(c, name='ofui_cfi_dde_request')
            import c_int32_t, c_char
            integer(c_int32_t), value :: conv
            character(len=*, kind=c_char), intent(in) :: item
            character(len=*, kind=c_char), intent(out) :: out_val
        end function dde_request

        integer(c_int32_t) function dde_poke$(conv, item, val) bind(c, name='ofui_cfi_dde_poke')
            import c_int32_t, c_char
            integer(c_int32_t), value :: conv
            character(len=*, kind=c_char), intent(in) :: item, val
        end function dde_poke$

        integer(c_int32_t) function dde_poke(conv, item, val) bind(c, name='ofui_cfi_dde_poke')
            import c_int32_t, c_char
            integer(c_int32_t), value :: conv
            character(len=*, kind=c_char), intent(in) :: item, val
        end function dde_poke

        integer(c_int32_t) function dde_execute$(conv, cmd) bind(c, name='ofui_cfi_dde_execute')
            import c_int32_t, c_char
            integer(c_int32_t), value :: conv
            character(len=*, kind=c_char), intent(in) :: cmd
        end function dde_execute$

        integer(c_int32_t) function dde_execute(conv, cmd) bind(c, name='ofui_cfi_dde_execute')
            import c_int32_t, c_char
            integer(c_int32_t), value :: conv
            character(len=*, kind=c_char), intent(in) :: cmd
        end function dde_execute

        integer(c_int32_t) function dde_disconnect$(conv) bind(c, name='ofui_cfi_dde_disconnect')
            import c_int32_t
            integer(c_int32_t), value :: conv
        end function dde_disconnect$

        integer(c_int32_t) function dde_disconnect(conv) bind(c, name='ofui_cfi_dde_disconnect')
            import c_int32_t
            integer(c_int32_t), value :: conv
        end function dde_disconnect

        integer(c_int32_t) function reg_get_string$(key_path, val_name, out_val) &
            bind(c, name='ofui_cfi_reg_get_string')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key_path, val_name
            character(len=*, kind=c_char), intent(out) :: out_val
        end function reg_get_string$

        integer(c_int32_t) function reg_get_string(key_path, val_name, out_val) &
            bind(c, name='ofui_cfi_reg_get_string')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key_path, val_name
            character(len=*, kind=c_char), intent(out) :: out_val
        end function reg_get_string

        integer(c_int32_t) function reg_set_string$(key_path, val_name, val) &
            bind(c, name='ofui_cfi_reg_set_string')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key_path, val_name, val
        end function reg_set_string$

        integer(c_int32_t) function reg_set_string(key_path, val_name, val) &
            bind(c, name='ofui_cfi_reg_set_string')
            import c_int32_t, c_char
            character(len=*, kind=c_char), intent(in) :: key_path, val_name, val
        end function reg_set_string
    end interface

contains
    type(cw_callback_t) function cw_cb(fn)
        procedure(cw_cb_noarg_i) :: fn
        cw_cb%magic = OFUI_CB_MAGIC
        cw_cb%sig = OFUI_CB_SIG_NOARG
        cw_cb%reserved = 0_c_int32_t
        cw_cb%fn_ptr = c_funloc(fn)
    end function cw_cb

    type(cw_callback_t) function cw_cb_int(fn)
        procedure(cw_cb_int_i) :: fn
        cw_cb_int%magic = OFUI_CB_MAGIC
        cw_cb_int%sig = OFUI_CB_SIG_INT
        cw_cb_int%reserved = 0_c_int32_t
        cw_cb_int%fn_ptr = c_funloc(fn)
    end function cw_cb_int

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
end module clearwin
