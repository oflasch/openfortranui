module ofui_ftn_test
    implicit none
    private
    public :: ftn_assert_true, ftn_assert_eq_int, ftn_assert_eq_str, ftn_test_summary
    public :: ftn_tmp_dir, ftn_tmp_path

    integer :: g_passed = 0
    integer :: g_failed = 0
contains
    subroutine ftn_assert_true(cond, label)
        logical, intent(in) :: cond
        character(len=*), intent(in) :: label
        if (cond) then
            g_passed = g_passed + 1
        else
            g_failed = g_failed + 1
            write(*, '(A,A)') 'FAIL: ', trim(label)
        end if
    end subroutine ftn_assert_true

    subroutine ftn_assert_eq_int(actual, expected, label)
        integer, intent(in) :: actual, expected
        character(len=*), intent(in) :: label
        if (actual == expected) then
            g_passed = g_passed + 1
        else
            g_failed = g_failed + 1
            write(*, '(A,A,A,I0,A,I0)') 'FAIL: ', trim(label), ' expected=', expected, ' actual=', actual
        end if
    end subroutine ftn_assert_eq_int

    subroutine ftn_assert_eq_str(actual, expected, label)
        character(len=*), intent(in) :: actual, expected
        character(len=*), intent(in) :: label
        if (trim(actual) == trim(expected)) then
            g_passed = g_passed + 1
        else
            g_failed = g_failed + 1
            write(*, '(A,A,A,A,A,A,A)') 'FAIL: ', trim(label), ' expected="', trim(expected), '" actual="', trim(actual), '"'
        end if
    end subroutine ftn_assert_eq_str

    function ftn_tmp_dir() result(dir)
        character(len=:), allocatable :: dir
        character(len=256) :: val
        integer :: st, ln
        call get_environment_variable('TMPDIR', val, length=ln, status=st)
        if (st /= 0 .or. ln == 0) then
            call get_environment_variable('TEMP', val, length=ln, status=st)
        end if
        if (st /= 0 .or. ln == 0) then
            call get_environment_variable('TMP', val, length=ln, status=st)
        end if
        if (st /= 0 .or. ln == 0) then
            dir = '.'
        else
            if (val(ln:ln) == '/' .or. val(ln:ln) == '\') then
                dir = val(1:ln - 1)
            else
                dir = val(1:ln)
            end if
        end if
    end function ftn_tmp_dir

    function ftn_tmp_path(name) result(path)
        character(len=*), intent(in) :: name
        character(len=:), allocatable :: path
        path = ftn_tmp_dir() // '/' // trim(name)
    end function ftn_tmp_path

    subroutine ftn_test_summary()
        write(*, '(A,I0,A,I0)') 'Fortran assertions passed: ', g_passed, ', failed: ', g_failed
        if (g_failed /= 0) then
            error stop 1
        end if
    end subroutine ftn_test_summary
end module ofui_ftn_test
