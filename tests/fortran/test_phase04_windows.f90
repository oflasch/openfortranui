program test_phase04_windows
    use iso_c_binding, only: c_int32_t, c_int64_t
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: wid, wid2, open_n
    integer(c_int64_t) :: hwnd
    character(len=64) :: title_out

    wid = open_window$('%ca[Fortran Window]%ww[300]%wh[180]%lw')
    call ftn_assert_true(wid > 0, 'open_window$ created valid window id')

    hwnd = get_window_handle$(wid)
    call ftn_assert_true(hwnd /= 0_c_int64_t, 'get_window_handle$ returned non-zero handle')
    call ftn_assert_true(get_window_handle(wid) == hwnd, 'get_window_handle alias matches')

    call set_window_text$(wid, 'Title From Fortran')
    call clearwin_string$('WINDOW_TEXT', title_out)
    call ftn_assert_eq_str(title_out, 'Title From Fortran', 'set_window_text$ updated title')

    call set_window_text(wid, 'Title Via Alias')
    call clearwin_string('WINDOW_TEXT', title_out)
    call ftn_assert_eq_str(title_out, 'Title Via Alias', 'set_window_text alias updated title')

    call show_window$(wid, 0)
    call show_window(wid, 1)
    call enable_window$(wid, 0)
    call enable_window(wid, 1)
    call window_update$(wid)

    open_n = clearwin_info$('OPEN_WINDOWS')
    call ftn_assert_eq_int(open_n, 1, 'OPEN_WINDOWS is 1')

    wid2 = open_window('%ca[Second]%lw')
    call ftn_assert_true(wid2 > 0, 'open_window alias created second window')
    call ftn_assert_eq_int(clearwin_info('OPEN_WINDOWS'), 2, 'OPEN_WINDOWS is 2')

    call close_window$(wid2)
    call close_window(wid)
    call ftn_assert_eq_int(clearwin_info$('OPEN_WINDOWS'), 0, 'OPEN_WINDOWS is 0 after close')

    call ftn_test_summary()
end program test_phase04_windows
