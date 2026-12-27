program test_phase05_controls
    use iso_c_binding, only: c_int32_t
    use clearwin
    use ofui_ftn_test
    implicit none

    integer(c_int32_t) :: count_val = 5_c_int32_t
    character(len=16) :: name_val = 'Fortran'
    character(len=32) :: out_text
    integer :: res

    res = winio$('%ca[Form]%id[100]%rd%id[101]%rs%id[102]%bt[Apply]', count_val, name_val, cw_cb(on_apply))
    call ftn_assert_eq_int(res, 3, 'winio$ bound 3 args for form')

    call set_control_text$(100, '42')
    call get_control_text$(100, out_text)
    call ftn_assert_eq_str(out_text, '42', 'get_control_text$ returns updated int')
    call ftn_assert_eq_int(count_val, 42, 'Fortran integer variable updated via live write-back')

    call set_control_text(101, 'ClearWin')
    call get_control_text(101, out_text)
    call ftn_assert_eq_str(out_text, 'ClearWin', 'get_control_text alias returns updated str')
    call ftn_assert_eq_str(name_val, 'ClearWin', 'Fortran character variable updated via live write-back')

    call enable_control$(100, 0)
    call enable_control(100, 1)
    call set_focus$(101)
    call set_focus(100)

    call ftn_test_summary()
contains
    integer(c_int32_t) function on_apply() bind(c)
        on_apply = 1_c_int32_t
    end function on_apply
end program test_phase05_controls
