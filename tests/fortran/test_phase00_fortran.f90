program test_phase00_fortran
    use ofui_core_mod
    use ofui_ftn_test
    implicit none

    call ftn_assert_eq_int(ofui_version$(), 100, 'ofui_version$ returns 100')
    call ftn_assert_eq_int(ofui_version(), 100, 'ofui_version alias returns 100')
    call ftn_assert_eq_int(ofui_headless_ready$(), 1, 'ofui_headless_ready$ returns 1')
    call ftn_assert_eq_int(ofui_headless_ready(), 1, 'ofui_headless_ready alias returns 1')

    call ftn_test_summary()
end program test_phase00_fortran
