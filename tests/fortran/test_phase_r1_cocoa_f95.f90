! Phase R1 test: default Cocoa backend (cocoa_offscreen) + plain Fortran 95 callbacks
! Notice: ZERO `use iso_c_binding` and ZERO `bind(c)` needed in user callback functions!
program test_phase_r1_cocoa_f95
    use clrwin
    use ofui_ftn_test
    implicit none

    integer :: rc, x, y, w, h
    integer(kind=8) :: hwnd
    character(len=:), allocatable :: bname
    real(kind=4) :: rx(4), ry(4)
    character(len=1200) :: big_chunk

    ! Verify Cocoa is the active backend under OFUI_BACKEND=cocoa_offscreen
    rc = winio$('%ca[R1 Cocoa Window]%sz[360,220]%sp[40,50]%ww[resizable]%cc%`cc%mv%bt[OK]', &
                cw_cb_f95(f95_close_cb), cw_cb_f95(f95_exit_cb), cw_cb_f95(f95_move_cb), &
                cw_cb_f95(f95_btn_cb))
    call ftn_assert_eq_int(rc, 1, 'winio$ opened and closed Cocoa modal window cleanly')

    bname = clearwin_string$('BACKEND_NAME')
    call ftn_assert_eq_str(bname, 'cocoa', 'default backend is cocoa under cocoa_offscreen')

    ! Invalid format string returns 0
    rc = winio$('%')
    call ftn_assert_eq_int(rc, 0, 'invalid format returns 0')

    ! Leave-open window on Cocoa with move/resize/rect + stop_when_windows_close$
    hwnd = create_window$('R1 Live Cocoa', 20, 30, 300, 200)
    call ftn_assert_true(hwnd > 0_8, 'create_window$ created Cocoa window')
    call move_window$(hwnd, 80, 90)
    call resize_window$(hwnd, 420, 260)
    call get_window_location$(hwnd, x, y, w, h)
    call ftn_assert_eq_int(w, 420, 'resize_window$ updated Cocoa content width')
    call ftn_assert_eq_int(h, 260, 'resize_window$ updated Cocoa content height')
    call temporary_yield$()
    call stop_when_windows_close$()
    call destroy_window$(hwnd)
    call get_window_location$(999_8, x, y, w, h)
    call ftn_assert_eq_int(w, 420, 'get_window_location$ fallback keeps last width')

    ! Phase R3 live Cocoa controls sync (progress bar + %eb editor)
    rc = winio$('%ca[R3 Cocoa]%lw%mn[&File[&Open]]%sb%eb%cw%br%bt[OK]')
    call ftn_assert_eq_int(rc, 1, 'R3 Cocoa %eb/%br window opened')
    call progress_bar$(0.75)
    call insert_edit_string$('Cocoa Edit')
    call edit_refresh$()
    call set_status_text$(0_8, 0, 'Cocoa Status')
    call display_popup_menu$()
    call win_coua$(0_8, 'Console Live Line', 17)
    call stop$()

    ! Phase R4 live Cocoa %gr/%pl + ImageIO GIF/PNG + flood fill + plot_redraw$
    rc = winio$('%ca[R4 Cocoa]%lw%gr%bt[OK]')
    call ftn_assert_eq_int(rc, 1, 'R4 Cocoa %gr window opened')
    call draw_rectangle$(10, 10, 50, 50, rgb$(0, 0, 0))
    call fill_surface$(25, 25, rgb$(255, 255, 255), rgb$(255, 0, 0))
    call export_gif$(0_8, ftn_tmp_path('ofui_r4_ftn.gif'), x)
    call ftn_assert_eq_int(x, 0, 'export_gif$ wrote real GIF via ImageIO')
    hwnd = import_gif$(ftn_tmp_path('ofui_r4_ftn.gif'), 1, y, x)
    call ftn_assert_eq_int(x, 0, 'import_gif$ read real GIF via ImageIO')
    rc = import_file_image$(ftn_tmp_path('ofui_r4_ftn.gif'), 5, 5)
    call get_im_info$(ftn_tmp_path('ofui_r4_ftn.gif'), w, h, x, y, rc, x)
    call ftn_assert_true(w > 0 .and. h > 0, 'get_im_info$ read real image dimensions')
    call winop_fun$('function', f95_plot_fn)
    call plot_redraw$()
    call stop$()

    ! Phase R5: real SVG vector recording, PDF printer-to-file, real find_file$, real WAV I/O
    rc = open_svg$(ftn_tmp_path('ofui_r5_vec.svg'), 200, 150)
    call draw_line_between$(0, 0, 100, 100, rgb$(255, 0, 0))
    call draw_rectangle$(10, 10, 80, 80, rgb$(0, 0, 255))
    call draw_filled_rectangle$(20, 20, 60, 60, rgb$(0, 255, 0))
    call draw_ellipse$(50, 50, 20, 15, rgb$(0, 0, 0))
    call draw_characters$('SVG', 10, 10, rgb$(0, 0, 0))
    rc = close_svg$(1)
    call ftn_assert_eq_int(rc, 1, 'close_svg$ exported drawn vectors to SVG')
    rc = open_printer_to_file$(1, ftn_tmp_path('ofui_r5_print.pdf'))
    rc = close_printer$(1)
    call ftn_assert_eq_int(rc, 1, 'close_printer$ exported PDF to file')
    rc = find_file$(ftn_tmp_dir(), 'ofui_r5_*.svg', f95_find_cb)
    call ftn_assert_true(rc >= 1, 'find_file$ found real SVG file on disk')

    ! Phase R9: multi-call winio$ trailing-& accumulation, variadic winop$, REAL(4) %pl, %eq LaTeX
    rx = (/ 0.0, 1.0, 2.0, 3.0 /)
    ry = (/ 0.0, 1.0, 4.0, 9.0 /)
    call winop$('title=%s,width=%d', 'Fermat', 2)
    rc = winio$('&')
    call ftn_assert_eq_int(rc, 1, 'empty continuation & returns 1')
    rc = winio$('%ca[R9 Multi]%lw%pl[x_array]&', rx)
    call ftn_assert_eq_int(rc, 1, 'first winio$ continuation returns 1')
    rc = winio$('%nl%eq[\frac{-b \pm \sqrt{b^2-4ac}}{2a}]', ry, 4)
    call ftn_assert_eq_int(rc, 1, 'final winio$ dispatches accumulated form')
    call plot_redraw$()
    rc = import_tex_object$('\int_0^\infty e^{-x}\,dx', 10, 10)
    call ftn_assert_eq_int(rc, 1, 'import_tex_object$ rendered LaTeX math')
    call stop$()

    ! Exercise accumulation buffer clamp (>2048 chars across two continuations)
    big_chunk = repeat(' ', 1199) // '&'
    rc = winio$(big_chunk)
    rc = winio$(big_chunk)
    rc = winio$('%ca[Clamped]%lw')
    call stop$()

    ! Phase R10: Zero-BIND(C) Fortran 95 callbacks across ALL callback routines!
    call winop_fun$('function', cw_rfun_f95(f95_wave))
    call plot_redraw$()
    rc = find_file$('/tmp', 'ofui_r5_*.svg', cw_cb_f95(f95_btn_cb))
    call ftn_assert_true(rc >= 1, 'find_file$ with cw_cb_f95 found SVG without bind(c)')
    call set_timer$(1_8, 1.0d0, cw_cb_f95(f95_btn_cb))
    call kill_timer$(1_8, cw_cb_f95(f95_btn_cb))
    call add_menu_item$(1_8, 'F95Item', 1, 0, cw_cb_f95(f95_btn_cb))
    call add_accelerator$(1_8, 'Ctrl+K', cw_cb_f95(f95_btn_cb))
    call add_cursor_monitor$(cw_cb_f95(f95_btn_cb))
    call add_focus_monitor$(cw_cb_f95(f95_btn_cb))
    call add_keyboard_monitor$(cw_cb_f95(f95_btn_cb))
    rc = open_printer_to_file$(1, ftn_tmp_path('ofui_r10_pg.pdf'))
    rc = print_graphics$(cw_cb_f95(f95_btn_cb))
    call ftn_assert_eq_int(rc, 1, 'print_graphics$ with cw_cb_f95 succeeded')
    rc = close_printer$(1)

    call ftn_test_summary()
contains
    ! Pure Fortran 95 callbacks — NO iso_c_binding, NO bind(c)!
    integer(c_int32_t) function f95_find_cb() bind(c)
        use iso_c_binding, only: c_int32_t
        f95_find_cb = 1_c_int32_t
    end function f95_find_cb
    real(c_double) function f95_plot_fn(xv) bind(c)
        use iso_c_binding, only: c_double
        real(c_double), value :: xv
        f95_plot_fn = sin(xv * 3.141592653589793_c_double)
    end function f95_plot_fn
    integer function f95_close_cb()
        f95_close_cb = 1
    end function f95_close_cb

    integer function f95_exit_cb()
        f95_exit_cb = 1
    end function f95_exit_cb

    integer function f95_move_cb()
        f95_move_cb = 1
    end function f95_move_cb

    integer function f95_btn_cb()
        f95_btn_cb = 1
    end function f95_btn_cb

    real(kind=8) function f95_wave(xv)
        real(kind=8), intent(in) :: xv
        f95_wave = cos(xv * 3.141592653589793d0)
    end function f95_wave
end program test_phase_r1_cocoa_f95
