program hello_clearwin
    use clrwin
    implicit none

    integer           :: count = 42
    character(len=32) :: name  = 'OpenFortranUI'
    integer           :: rc

    rc = winio$('%ca[Hello ClearWin+]%ob[Parameters]' // &
                'Name:  %20rs%nl' // &
                'Count: %rd' // &
                '%cb%nl%cn%bt[Run]  %bt[Quit,EXIT]', &
                name, count, cw_cb_f95(on_run))
    if (rc /= 1) error stop 1
contains
    ! Pure Fortran 95 callback — no iso_c_binding or bind(c) required
    integer function on_run()
        integer :: mrc
        mrc = winio$('%ca[Result]Hello, %ws%nlCount: %wd%nl%cn%bt[OK,EXIT]', &
                     name, count)
        on_run = mrc
    end function on_run
end program hello_clearwin
