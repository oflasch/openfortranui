program test_phase12_gl_print
    use iso_c_binding, only: c_int32_t
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: ok, ios, u

    ok = open_printer$(1)
    call ftn_assert_eq_int(1, ok, 'open_printer$ ok')
    call new_page$()
    ok = do_copies$(1, 2)
    call ftn_assert_eq_int(1, ok, 'do_copies$ ok')
    ok = print_graphics$(print_cb)
    call ftn_assert_eq_int(1, ok, 'print_graphics$ ok')
    call print_graphics_page$()
    ok = close_printer$(1)
    call ftn_assert_eq_int(1, ok, 'close_printer$ ok')

    ok = open_printer1$(1)
    call ftn_assert_eq_int(1, ok, 'open_printer1$ ok')
    ok = close_printer_only$(1)
    call ftn_assert_eq_int(1, ok, 'close_printer_only$ ok')

    ok = open_printer_to_file$(1, ftn_tmp_path('ofui_prn.ps'))
    call ftn_assert_eq_int(1, ok, 'open_printer_to_file$ ok')
    ok = close_printer(1)
    ok = open_printer1_to_file$(1, ftn_tmp_path('ofui_prn2.ps'))
    call ftn_assert_eq_int(1, ok, 'open_printer1_to_file$ ok')
    ok = close_printer_only(1)

    ok = select_printer$('Default', 'LPT1')
    call ftn_assert_eq_int(1, ok, 'select_printer$ ok')
    call set_printer_orientation$(2)
    call ftn_assert_eq_int(2, get_printer_orientation$(), 'printer orientation 2')
    call printer_dialog_options$(1, 1, 1, 1, 1, 1, 1, 1, 1)

    ok = open_metafile$(1)
    call ftn_assert_eq_int(1, ok, 'open_metafile$ ok')
    ok = close_metafile$(1)
    call ftn_assert_eq_int(1, ok, 'close_metafile$ ok')

    ok = open_svg$(ftn_tmp_path('ofui_phase12_ftn.svg'), 200, 150)
    call ftn_assert_eq_int(1, ok, 'open_svg$ ok')
    ok = close_svg$(1)
    call ftn_assert_eq_int(1, ok, 'close_svg$ ok')

    ok = open_svg1$(ftn_tmp_path('ofui_phase12_ftn2.svg'), 200, 150, 2)
    call ftn_assert_eq_int(1, ok, 'open_svg1$ ok')
    ok = close_svg(2)
    call ftn_assert_eq_int(1, ok, 'close_svg ok')

    open(newunit=u, file=ftn_tmp_path('ofui_phase12_ftn.svg'), status='old', iostat=ios)
    if (ios == 0) close(u, status='delete')
    open(newunit=u, file=ftn_tmp_path('ofui_phase12_ftn2.svg'), status='old', iostat=ios)
    if (ios == 0) close(u, status='delete')

    call ftn_test_summary()
contains
    integer(c_int32_t) function print_cb() bind(c)
        print_cb = 1_c_int32_t
    end function print_cb
end program test_phase12_gl_print
