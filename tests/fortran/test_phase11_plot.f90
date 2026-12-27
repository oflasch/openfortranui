program test_phase11_plot
    use iso_c_binding, only: c_double
    use clrwin
    use ofui_ftn_test
    implicit none

    real(c_double) :: px, py, dx, dy
    integer :: err

    call winop$('%pl[title=FortranXY,x_axis=Time,y_axis=Amp,frame,gridlines,colour=blue,symbol=1]')
    call winop('%pl[scale=linear,link=lines]')
    call winop_int$('symbol', 4)
    call winop_int('width', 2)
    call winop_flt$('x_min', 0.0_c_double)
    call winop_flt('x_max', 10.0_c_double)
    call winop_clr$('colour', rgb$(200, 20, 20))
    call winop_clr('color', rgb(20, 20, 200))
    call winop_str$('title', 'Updated Plot')
    call winop_str('x_axis', 'Seconds')
    call winop_fun$('function', my_fn)
    call winop_fun('function', my_fn)

    err = change_plot_int$(1, 'symbol', 1, 6)
    call ftn_assert_eq_int(0, err, 'change_plot_int$ ok')
    err = change_plot_int(1, 'pen_style', 1, 1)
    call ftn_assert_eq_int(0, err, 'change_plot_int ok')
    err = change_plot_dbl$(1, 'y_max', 1, 25.0_c_double)
    call ftn_assert_eq_int(0, err, 'change_plot_dbl$ ok')
    err = change_plot_dbl(1, 'y_min', 1, 0.0_c_double)
    call ftn_assert_eq_int(0, err, 'change_plot_dbl ok')
    err = change_plot_chr$(1, 'y_axis', 1, 'Voltage')
    call ftn_assert_eq_int(0, err, 'change_plot_chr$ ok')
    err = change_plot_chr(1, 'title', 1, 'Final')
    call ftn_assert_eq_int(0, err, 'change_plot_chr ok')

    err = get_plot_point$(0.5_c_double, 0.5_c_double, px, py)
    call ftn_assert_eq_int(0, err, 'get_plot_point$ ok')
    err = get_plot_data$(int(px), int(py), dx, dy)
    call ftn_assert_eq_int(0, err, 'get_plot_data$ ok')
    err = get_plot_point(0.5_c_double, 0.5_c_double, px, py)
    err = get_plot_data(int(px), int(py), dx, dy)

    call plot_redraw$()
    call plot_redraw()
    call simpleplot_redraw$()
    call simpleplot_redraw()

    call ftn_test_summary()
contains
    real(c_double) function my_fn(x) bind(c)
        real(c_double), value :: x
        my_fn = x * x
    end function my_fn
end program test_phase11_plot
