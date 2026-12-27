program test_phase04_windows
    use iso_c_binding, only: c_int32_t, c_int64_t
    use clearwin
    use ofui_ftn_test
    implicit none

    integer(c_int64_t) :: hwnd, hwnd2, prev_def
    integer(c_int32_t) :: x, y, w, h, nlen
    character(len=64) :: title_out

    hwnd = create_window$('Fortran Window', 10, 20, 300, 180)
    call ftn_assert_true(hwnd > 0_c_int64_t, 'create_window$ created valid window handle')
    call ftn_assert_true(get_default_window$() == hwnd, 'get_default_window$ matches')

    call move_window$(hwnd, 40, 50)
    call resize_window$(hwnd, 400, 260)
    call get_window_location$(hwnd, x, y, w, h)
    call ftn_assert_eq_int(x, 40, 'move_window$ x')
    call ftn_assert_eq_int(y, 50, 'move_window$ y')
    call ftn_assert_eq_int(w, 400, 'resize_window$ w')
    call ftn_assert_eq_int(h, 260, 'resize_window$ h')

    nlen = get_clearwin_text$(hwnd, title_out, 1)
    call ftn_assert_true(nlen > 0, 'get_clearwin_text$ returned title')
    call ftn_assert_eq_str(title_out, 'Fortran Window', 'get_clearwin_text$ matches')

    call set_control_visibility$(hwnd, 0)
    call set_control_visibility(hwnd, 1)
    call update_window$(hwnd)
    call update_window(hwnd)
    call clear_window$(hwnd)
    call clear_window(hwnd)

    call ftn_assert_eq_int(int(clearwin_info$('OPEN_WINDOWS')), 1, 'OPEN_WINDOWS is 1')

    hwnd2 = create_window('Second', 0, 0, 200, 120)
    call ftn_assert_true(hwnd2 > 0_c_int64_t, 'create_window alias created second window')
    prev_def = set_default_window$(hwnd)
    call ftn_assert_true(prev_def == hwnd2, 'set_default_window$ returned previous')
    call ftn_assert_eq_int(int(clearwin_info('OPEN_WINDOWS')), 2, 'OPEN_WINDOWS is 2')

    call destroy_window$(hwnd2)
    call destroy_window(hwnd)
    call ftn_assert_eq_int(int(clearwin_info$('OPEN_WINDOWS')), 0, 'OPEN_WINDOWS is 0 after destroy')

    call ftn_test_summary()
end program test_phase04_windows
