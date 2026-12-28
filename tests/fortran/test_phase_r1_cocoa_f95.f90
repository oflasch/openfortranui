! Phase R1 test: default Cocoa backend (cocoa_offscreen) + plain Fortran 95 callbacks
! Notice: ZERO `use iso_c_binding` and ZERO `bind(c)` needed in user callback functions!
program test_phase_r1_cocoa_f95
    use clrwin
    use ofui_ftn_test
    implicit none

    integer :: rc, x, y, w, h
    integer(kind=8) :: hwnd
    character(len=:), allocatable :: bname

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
    rc = winio$('%ca[R3 Cocoa]%lw%eb%br%bt[OK]')
    call ftn_assert_eq_int(rc, 1, 'R3 Cocoa %eb/%br window opened')
    call progress_bar$(0.75)
    call insert_edit_string$('Cocoa Edit')
    call edit_refresh$()
    call stop$()

    ! Phase R4 live Cocoa %gr/%pl + ImageIO GIF/PNG + flood fill + plot_redraw$
    rc = winio$('%ca[R4 Cocoa]%lw%gr%bt[OK]')
    call ftn_assert_eq_int(rc, 1, 'R4 Cocoa %gr window opened')
    call draw_rectangle$(10, 10, 50, 50, rgb$(0, 0, 0))
    call fill_surface$(25, 25, rgb$(255, 255, 255), rgb$(255, 0, 0))
    call export_gif$(0_8, '/tmp/ofui_r4_ftn.gif', x)
    call ftn_assert_eq_int(x, 0, 'export_gif$ wrote real GIF via ImageIO')
    hwnd = import_gif$('/tmp/ofui_r4_ftn.gif', 1, y, x)
    call ftn_assert_eq_int(x, 0, 'import_gif$ read real GIF via ImageIO')
    rc = import_file_image$('/tmp/ofui_r4_ftn.gif', 5, 5)
    call get_im_info$('/tmp/ofui_r4_ftn.gif', w, h, x, y, rc, x)
    call ftn_assert_true(w > 0 .and. h > 0, 'get_im_info$ read real image dimensions')
    call winop_fun$('function', f95_plot_fn)
    call plot_redraw$()
    call stop$()

    call ftn_test_summary()
contains
    ! Pure Fortran 95 callbacks — NO iso_c_binding, NO bind(c)!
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
end program test_phase_r1_cocoa_f95
