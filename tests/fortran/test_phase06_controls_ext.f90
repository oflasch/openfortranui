program test_phase06_controls_ext
    use iso_c_binding, only: c_float, c_int64_t
    use clearwin
    use ofui_ftn_test
    implicit none

    integer(c_int64_t) :: h = 10_c_int64_t

    call progress_bar$(0.65_c_float)
    call progress_bar(0.80_c_float)
    call set_max_dialog_size$(800, 600)
    call set_max_dialog_size(1024, 768)
    call set_max_lines$(h, 500)
    call set_max_lines(h, 1000)
    call set_all_max_lines$(2000)
    call set_all_max_lines(4000)
    call unfreeze_window_contents$(h)
    call unfreeze_window_contents(h)
    call adjust_ib_sizes$(h)
    call adjust_ib_sizes(h)

    call ftn_test_summary()
end program test_phase06_controls_ext
