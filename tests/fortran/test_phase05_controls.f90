program test_phase05_controls
    use iso_c_binding, only: c_int32_t, c_int64_t, c_double
    use clearwin
    use ofui_ftn_test
    implicit none

    integer(c_int32_t) :: count_val = 5_c_int32_t
    character(len=16) :: name_val = 'Fortran'
    integer(c_int64_t) :: h = 100_c_int64_t
    integer :: res

    res = winio$('%ca[Form]%lw%id[100]%rd%id[101]%rs%id[102]%bt[Apply]', count_val, name_val, cw_cb(on_apply))
    call ftn_assert_eq_int(res, 1, 'winio$ opened form with 3 args')

    call set_control_back_colour$(h, rgb$(240, 240, 240))
    call set_control_back_colour(h, rgb(255, 255, 255))
    call set_control_text_colour$(h, rgb$(0, 0, 128))
    call set_control_text_colour(h, rgb(0, 0, 0))
    call set_integer_limits$(h, 0, 100)
    call set_integer_limits(h, -50, 50)
    call set_float_limits$(h, 0.0_c_double, 10.0_c_double)
    call set_float_limits(h, -1.0_c_double, 1.0_c_double)
    call set_highlighted$(h)
    call set_highlighted(h)
    call set_increment$(h, 0.5_c_double)
    call set_increment(h, 1.0_c_double)
    call unblank_control$(h)
    call unblank_control(h)
    call set_user_data$(h, 98765_c_int64_t)
    call ftn_assert_eq_int(int(get_user_data$(h)), 98765, 'get_user_data$ round-trip')
    call set_user_data(h, 43210_c_int64_t)
    call ftn_assert_eq_int(int(get_user_data(h)), 43210, 'get_user_data alias round-trip')

    call ftn_test_summary()
contains
    integer(c_int32_t) function on_apply() bind(c)
        on_apply = 1_c_int32_t
    end function on_apply
end program test_phase05_controls
