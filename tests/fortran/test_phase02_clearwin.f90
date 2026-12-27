program test_phase02_clearwin
    use iso_c_binding, only: c_int32_t, c_int8_t, c_int16_t, c_int64_t, c_float, c_double
    use clrwin
    use ofui_ftn_test
    implicit none

    integer(c_int8_t) :: i8 = 5_c_int8_t
    integer(c_int16_t) :: i16 = 120_c_int16_t
    integer(c_int32_t) :: i32 = 42_c_int32_t
    integer(c_int64_t) :: i64 = 999999_c_int64_t
    real(c_float) :: r32 = 1.5_c_float
    real(c_double) :: r64 = 2.75_c_double
    logical :: flag = .true.
    character(len=16) :: title = 'Hello ClearWin'
    integer(c_int32_t) :: arr1(3) = [10, 20, 30]
    real(c_double) :: arr2(2, 2) = reshape([1.0d0, 2.0d0, 3.0d0, 4.0d0], [2, 2])
    integer :: res
    integer(c_int64_t) :: info_val
    character(len=:), allocatable :: str_val

    res = winio$('%ca[Phase 2]%rd%rf%dd%rs%bt[Go]', i32, r32, r64, title, cw_cb(my_noarg_cb))
    call ftn_assert_eq_int(res, 1, 'winio$ succeeded with 5 bound arguments')

    res = winio('%ca[Alias]%id%dd%bt[Run]', i8, i16, i64, flag, arr1, arr2, cw_cb_int(my_int_cb))
    call ftn_assert_eq_int(res, 1, 'winio standard alias succeeded with 7 bound arguments')

    call winop$('%pl[frame,gridlines]', i32)
    call winop('%pl[colour=blue]', r64)

    call window_update$(i32)
    call window_update()

    info_val = clearwin_info$('ARG_COUNT')
    call ftn_assert_eq_int(int(info_val), 7, 'clearwin_info$ ARG_COUNT reflects last winio')
    info_val = clearwin_info('UPDATE_COUNT')
    call ftn_assert_eq_int(int(info_val), 2, 'clearwin_info UPDATE_COUNT reflects updates')
    info_val = clearwin_info('UNKNOWN_KEY')
    call ftn_assert_eq_int(int(info_val), 0, 'clearwin_info unknown returns 0')

    str_val = clearwin_string$('LAST_FORMAT')
    call ftn_assert_eq_str(str_val, '%ca[Alias]%id%dd%bt[Run]', 'clearwin_string$ LAST_FORMAT')
    str_val = clearwin_string('UNKNOWN_STR')
    call ftn_assert_eq_str(str_val, '', 'clearwin_string unknown returns empty')

    call set_clearwin_info$('USER_DATA', 1234)
    call ftn_assert_eq_int(int(clearwin_info$('USER_DATA')), 1234, 'set_clearwin_info$ round-trip')
    call set_clearwin_info('USER_DATA', 5678)
    call ftn_assert_eq_int(int(clearwin_info('USER_DATA')), 5678, 'set_clearwin_info alias round-trip')

    call set_clearwin_string$('CURRENT_URL', 'https://example.org')
    call ftn_assert_eq_str(clearwin_string$('CURRENT_URL'), 'https://example.org', 'set_clearwin_string$')
    call set_clearwin_string('CURRENT_URL', 'https://openfortranui.org')
    call ftn_assert_eq_str(clearwin_string('CURRENT_URL'), 'https://openfortranui.org', 'set_clearwin_string alias')

    call set_clearwin_float$('MY_FLT', 3.25_c_double)
    call ftn_assert_true(abs(clearwin_float$('MY_FLT') - 3.25_c_double) < 1.0d-9, 'clearwin_float$')
    call set_clearwin_float('MY_FLT', 6.5_c_double)
    call ftn_assert_true(abs(clearwin_float('MY_FLT') - 6.5_c_double) < 1.0d-9, 'clearwin_float alias')

    ! Test complex (unsupported type ignored safely) and trailing spaces in format
    block
        complex :: z = (1.0, 2.0)
        character(len=16) :: padded_fmt = '%nl             '
        res = winio$(padded_fmt, z)
        call ftn_assert_eq_int(res, 1, 'unsupported complex type ignored cleanly')
        call ftn_assert_eq_int(int(clearwin_info$('ARG_COUNT')), 0, 'complex arg skipped')
    end block

    call ftn_test_summary()
contains
    integer(c_int32_t) function my_noarg_cb() bind(c)
        my_noarg_cb = 11_c_int32_t
    end function my_noarg_cb

    integer(c_int32_t) function my_int_cb(v) bind(c)
        integer(c_int32_t), value :: v
        my_int_cb = v + 1_c_int32_t
    end function my_int_cb
end program test_phase02_clearwin
