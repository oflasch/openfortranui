program test_phase12_gl_print
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: ok, ios, u

    ok = gl_create$(320, 240)
    call ftn_assert_eq_int(1, ok, 'gl_create$ ok')
    ok = gl_make_current$()
    call ftn_assert_eq_int(1, ok, 'gl_make_current$ ok')
    ok = gl_swap_buffers$()
    call ftn_assert_eq_int(1, ok, 'gl_swap_buffers$ ok')

    ok = gl_create(400, 300)
    call ftn_assert_eq_int(1, ok, 'gl_create ok')
    ok = gl_make_current()
    call ftn_assert_eq_int(1, ok, 'gl_make_current ok')
    ok = gl_swap_buffers()
    call ftn_assert_eq_int(1, ok, 'gl_swap_buffers ok')

    ok = open_printer$('FortranJob')
    call ftn_assert_eq_int(1, ok, 'open_printer$ ok')
    ok = new_page$()
    call ftn_assert_eq_int(1, ok, 'new_page$ ok')
    ok = print_window$(1)
    call ftn_assert_eq_int(1, ok, 'print_window$ ok')
    ok = print_graphics$()
    call ftn_assert_eq_int(1, ok, 'print_graphics$ ok')
    ok = close_printer$()
    call ftn_assert_eq_int(1, ok, 'close_printer$ ok')

    ok = open_printer('FortranJob2')
    call ftn_assert_eq_int(1, ok, 'open_printer ok')
    ok = new_page()
    call ftn_assert_eq_int(1, ok, 'new_page ok')
    ok = print_window(2)
    call ftn_assert_eq_int(1, ok, 'print_window ok')
    ok = print_graphics()
    call ftn_assert_eq_int(1, ok, 'print_graphics ok')
    ok = close_printer()
    call ftn_assert_eq_int(1, ok, 'close_printer ok')

    ok = open_metafile$(200, 150)
    call ftn_assert_eq_int(1, ok, 'open_metafile$ ok')
    ok = close_metafile$()
    call ftn_assert_eq_int(1, ok, 'close_metafile$ ok')
    ok = play_metafile$()
    call ftn_assert_eq_int(1, ok, 'play_metafile$ ok')
    ok = export_metafile$('/tmp/ofui_phase12_ftn.svg')
    call ftn_assert_eq_int(1, ok, 'export_metafile$ svg ok')
    ok = export_metafile('/tmp/ofui_phase12_ftn.pdf')
    call ftn_assert_eq_int(1, ok, 'export_metafile pdf ok')

    ok = open_metafile(200, 150)
    call ftn_assert_eq_int(1, ok, 'open_metafile ok')
    ok = close_metafile()
    call ftn_assert_eq_int(1, ok, 'close_metafile ok')
    ok = play_metafile()
    call ftn_assert_eq_int(1, ok, 'play_metafile ok')

    ! Clean up temporary files
    open(newunit=u, file='/tmp/ofui_phase12_ftn.svg', status='old', iostat=ios)
    if (ios == 0) close(u, status='delete')
    open(newunit=u, file='/tmp/ofui_phase12_ftn.pdf', status='old', iostat=ios)
    if (ios == 0) close(u, status='delete')

    call ftn_test_summary()
end program test_phase12_gl_print
