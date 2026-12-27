program test_phase11_plot
    use iso_c_binding, only: c_double
    use clearwin
    use ofui_ftn_test
    implicit none

    real(c_double) :: x(5), y(5), vals(4), th(4), rad(4), z(9)
    integer :: ok

    x = [1.0_c_double, 2.0_c_double, 3.0_c_double, 4.0_c_double, 5.0_c_double]
    y = [1.0_c_double, 4.0_c_double, 9.0_c_double, 16.0_c_double, 25.0_c_double]
    vals = [10.0_c_double, 25.0_c_double, 15.0_c_double, 30.0_c_double]
    th = [0.0_c_double, 1.5_c_double, 3.0_c_double, 4.5_c_double]
    rad = [1.0_c_double, 2.0_c_double, 1.5_c_double, 2.5_c_double]
    z = [0.0_c_double, 1.0_c_double, 0.0_c_double, &
         1.0_c_double, 2.0_c_double, 1.0_c_double, &
         0.0_c_double, 1.0_c_double, 0.0_c_double]

    call winop$('%pl[title=FortranXY,frame,gridlines,colour=blue,symbol=1]')
    ok = plot_xy$(x, y, 5)
    call ftn_assert_eq_int(1, ok, 'plot_xy$ ok')

    call winop('%pl[title=FortranBar,barmode=vertical]')
    ok = plot_xy(x, y, 5)
    call ftn_assert_eq_int(1, ok, 'plot_xy ok')

    ok = plot_bar$(vals, 4)
    call ftn_assert_eq_int(1, ok, 'plot_bar$ ok')
    ok = plot_bar(vals, 4)
    call ftn_assert_eq_int(1, ok, 'plot_bar ok')

    ok = plot_hist$(y, 5)
    call ftn_assert_eq_int(1, ok, 'plot_hist$ ok')
    ok = plot_hist(y, 5)
    call ftn_assert_eq_int(1, ok, 'plot_hist ok')

    ok = plot_pie$(vals, 4)
    call ftn_assert_eq_int(1, ok, 'plot_pie$ ok')
    ok = plot_pie(vals, 4)
    call ftn_assert_eq_int(1, ok, 'plot_pie ok')

    ok = plot_polar$(th, rad, 4)
    call ftn_assert_eq_int(1, ok, 'plot_polar$ ok')
    ok = plot_polar(th, rad, 4)
    call ftn_assert_eq_int(1, ok, 'plot_polar ok')

    ok = plot_contour$(z, 3, 3, 3)
    call ftn_assert_eq_int(1, ok, 'plot_contour$ ok')
    ok = plot_contour(z, 3, 3, 3)
    call ftn_assert_eq_int(1, ok, 'plot_contour ok')

    ok = plot_surface$(z, 3, 3)
    call ftn_assert_eq_int(1, ok, 'plot_surface$ ok')
    ok = plot_surface(z, 3, 3)
    call ftn_assert_eq_int(1, ok, 'plot_surface ok')

    call ftn_test_summary()
end program test_phase11_plot
