program test_phase13_compliance
    use iso_c_binding, only: c_double
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: wid, rc, px, ok, ios, u
    integer :: count_val
    real(c_double) :: xs(4), ys(4), z(9)
    character(len=64) :: title, clip_out, reg_out, dde_out

    ! 1. Window + Layout + Basic & Extended Controls ($ and standard APIs)
    count_val = 42
    title = 'OpenFortranUI'
    rc = winio$('%ca[Compliance]%ob[Inputs]%rs%nl%rd%cb%bt[OK]', title, count_val)
    call ftn_assert_eq_int(2, rc, 'compliance winio$ ok')

    wid = open_window$('%ca[ComplianceWin]%ww[640]%wh[480]')
    call ftn_assert_true(wid > 0, 'open_window$ ok')
    call set_window_text$(wid, 'UpdatedCompliance')
    call show_window$(wid, 1)
    call enable_window$(wid, 1)

    ! 2. Chrome (Menu + Status bar)
    call set_status_text$(0, 'Ready')
    call enable_menu_item$(1, 1)
    call check_menu_item$(1, 1)

    ! 3. OS Services (Clipboard + Profile INI)
    call copy_to_clipboard$('OFUI-Compliance')
    clip_out = ''
    call paste_from_clipboard$(clip_out)
    call ftn_assert_eq_str('OFUI-Compliance', trim(clip_out), 'clipboard roundtrip')
    call write_profile_string$('App', 'Mode', 'Verified')

    ! 4. 2D Graphics + Bitmap
    call clear_graphics$(255, 255, 255)
    call set_pen$(200, 10, 10, 1)
    call draw_line$(0, 0, 50, 50)
    call set_pixel$(10, 10, 12, 34, 56)
    px = get_pixel$(10, 10)
    call ftn_assert_true(px /= 0, 'get_pixel$ non-zero')

    ! 5. Scientific Plotting (%pl)
    xs = [1.0_c_double, 2.0_c_double, 3.0_c_double, 4.0_c_double]
    ys = [1.0_c_double, 4.0_c_double, 9.0_c_double, 16.0_c_double]
    z = [0.0_c_double, 1.0_c_double, 0.0_c_double, &
         1.0_c_double, 3.0_c_double, 1.0_c_double, &
         0.0_c_double, 1.0_c_double, 0.0_c_double]
    call winop$('%pl[title=CompliancePlot,frame,gridlines,symbol=1]')
    ok = plot_xy$(xs, ys, 4)
    call ftn_assert_eq_int(1, ok, 'compliance plot_xy$')
    ok = plot_contour$(z, 3, 3, 3)
    call ftn_assert_eq_int(1, ok, 'compliance plot_contour$')
    ok = plot_surface$(z, 3, 3)
    call ftn_assert_eq_int(1, ok, 'compliance plot_surface$')

    ! 6. OpenGL + Printing + Vector Metafile
    ok = gl_create$(320, 240)
    call ftn_assert_eq_int(1, ok, 'compliance gl_create$')
    ok = gl_make_current$()
    call ftn_assert_eq_int(1, ok, 'compliance gl_make_current$')
    ok = gl_swap_buffers$()
    call ftn_assert_eq_int(1, ok, 'compliance gl_swap_buffers$')

    ok = open_printer$('CompliancePrint')
    call ftn_assert_eq_int(1, ok, 'compliance open_printer$')
    ok = print_graphics$()
    call ftn_assert_eq_int(1, ok, 'compliance print_graphics$')
    ok = close_printer$()
    call ftn_assert_eq_int(1, ok, 'compliance close_printer$')

    ok = open_metafile$(200, 150)
    call ftn_assert_eq_int(1, ok, 'compliance open_metafile$')
    ok = close_metafile$()
    call ftn_assert_eq_int(1, ok, 'compliance close_metafile$')
    ok = export_metafile$('/tmp/ofui_compliance.svg')
    call ftn_assert_eq_int(1, ok, 'compliance export_metafile$ svg')
    open(newunit=u, file='/tmp/ofui_compliance.svg', status='old', iostat=ios)
    if (ios == 0) close(u, status='delete')

    ! 7. Win32-only Surface Stubs (both $ and standard aliases return -8 = -OFUI_ERR_NOT_SUPPORTED)
    call ftn_assert_eq_int(-8, send_message$(1, 16, 0, 0), 'send_message$ stub')
    call ftn_assert_eq_int(-8, send_message(1, 16, 0, 0), 'send_message stub')
    call ftn_assert_eq_int(-8, post_message$(1, 16, 0, 0), 'post_message$ stub')
    call ftn_assert_eq_int(-8, post_message(1, 16, 0, 0), 'post_message stub')
    call ftn_assert_eq_int(-8, create_activex$('Shell.Explorer', 200, 200), 'create_activex$ stub')
    call ftn_assert_eq_int(-8, create_activex('Shell.Explorer', 200, 200), 'create_activex stub')
    call ftn_assert_eq_int(-8, dde_connect$('Excel', 'System'), 'dde_connect$ stub')
    call ftn_assert_eq_int(-8, dde_connect('Excel', 'System'), 'dde_connect stub')
    dde_out = 'x'
    call ftn_assert_eq_int(-8, dde_request$(1, 'Topics', dde_out), 'dde_request$ stub')
    call ftn_assert_eq_int(-8, dde_request(1, 'Topics', dde_out), 'dde_request stub')
    call ftn_assert_eq_int(-8, dde_poke$(1, 'R1C1', '99'), 'dde_poke$ stub')
    call ftn_assert_eq_int(-8, dde_poke(1, 'R1C1', '99'), 'dde_poke stub')
    call ftn_assert_eq_int(-8, dde_execute$(1, '[QUIT]'), 'dde_execute$ stub')
    call ftn_assert_eq_int(-8, dde_execute(1, '[QUIT]'), 'dde_execute stub')
    call ftn_assert_eq_int(-8, dde_disconnect$(1), 'dde_disconnect$ stub')
    call ftn_assert_eq_int(-8, dde_disconnect(1), 'dde_disconnect stub')
    reg_out = 'x'
    call ftn_assert_eq_int(-8, reg_get_string$('HKCU\\Software\\OFUI', 'Key', reg_out), 'reg_get_string$ stub')
    call ftn_assert_eq_int(-8, reg_get_string('HKCU\\Software\\OFUI', 'Key', reg_out), 'reg_get_string stub')
    call ftn_assert_eq_int(-8, reg_set_string$('HKCU\\Software\\OFUI', 'Key', 'Val'), 'reg_set_string$ stub')
    call ftn_assert_eq_int(-8, reg_set_string('HKCU\\Software\\OFUI', 'Key', 'Val'), 'reg_set_string stub')

    call close_window$(wid)
    call ftn_test_summary()
end program test_phase13_compliance
