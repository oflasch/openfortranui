program test_phase13_compliance
    use iso_c_binding, only: c_int32_t, c_int64_t, c_double
    use clrwin
    use ofui_ftn_test
    implicit none

    integer(c_int64_t) :: hwnd
    integer(c_int32_t) :: rc, px, ok, ios, u, count_val, err
    real(c_double) :: xp, yp
    character(len=64) :: title, clip_out

    ! 1. Window + Layout + Basic Controls via official USE clrwin
    count_val = 42
    title = 'OpenFortranUI'
    rc = winio$('%ca[Compliance]%ob[Inputs]%rs%nl%rd%cb%bt[OK]', title, count_val)
    call ftn_assert_eq_int(1, rc, 'compliance winio$ ok')

    hwnd = create_window$('ComplianceWin', 10, 10, 640, 480)
    call ftn_assert_true(hwnd > 0_c_int64_t, 'create_window$ ok')
    call set_control_visibility$(hwnd, 1)
    call update_window$(hwnd)

    ! 2. Chrome (Menu + Status bar)
    call set_status_text$(hwnd, 0, 'Ready')
    call add_menu_item$(hwnd, '&Run', 1, 1, comp_cb)

    ! 3. OS Services (Clipboard)
    ok = copy_to_clipboard$('OFUI-Compliance', 15, 1)
    call ftn_assert_eq_int(1, ok, 'copy_to_clipboard$ ok')
    clip_out = ''
    rc = copy_from_clipboard$(clip_out, 64, 1)
    call ftn_assert_eq_str('OFUI-Compliance', trim(clip_out), 'clipboard roundtrip')

    ! 4. 2D Graphics + Bitmap
    call clear_screen$()
    call set_line_width$(1)
    call draw_line_between$(0, 0, 50, 50, rgb$(200, 10, 10))
    call draw_point$(10, 10, rgb$(12, 34, 56))
    call get_point$(10, 10, px)
    call ftn_assert_true(px /= 0, 'get_point$ non-zero')

    ! 5. Scientific Plotting (%pl)
    call winop$('%pl[title=CompliancePlot,frame,gridlines,symbol=1]')
    err = get_plot_point$(0.5_c_double, 0.5_c_double, xp, yp)
    call ftn_assert_eq_int(0, err, 'compliance get_plot_point$')
    call plot_redraw$()

    ! 6. Printing + Vector Metafile + SVG
    ok = open_printer$(1)
    call ftn_assert_eq_int(1, ok, 'compliance open_printer$')
    ok = print_graphics$(comp_cb)
    call ftn_assert_eq_int(1, ok, 'compliance print_graphics$')
    ok = close_printer$(1)
    call ftn_assert_eq_int(1, ok, 'compliance close_printer$')

    ok = open_svg$(ftn_tmp_path('ofui_compliance.svg'), 200, 150)
    call ftn_assert_eq_int(1, ok, 'compliance open_svg$')
    ok = close_svg$(1)
    call ftn_assert_eq_int(1, ok, 'compliance close_svg$')
    open(newunit=u, file=ftn_tmp_path('ofui_compliance.svg'), status='old', iostat=ios)
    if (ios == 0) close(u, status='delete')

    call destroy_window$(hwnd)
    call ftn_test_summary()
contains
    integer(c_int32_t) function comp_cb() bind(c)
        comp_cb = 1_c_int32_t
    end function comp_cb
end program test_phase13_compliance
