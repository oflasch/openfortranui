program test_phase10_graphics
    use iso_c_binding, only: c_int32_t, c_int64_t, c_double
    use clearwin
    use ofui_ftn_test
    implicit none

    integer(c_int32_t) :: px_rgb, red_col, green_col, blue_col, err, ios, u
    integer(c_int32_t) :: ix(4), iy(4), rw, rh
    integer(c_int64_t) :: hbmp
    real(c_double) :: bx(4), by(4), dashes(2)

    red_col = rgb$(255, 0, 0)
    green_col = rgb$(0, 200, 0)
    blue_col = rgb(0, 0, 255)
    call ftn_assert_eq_int(red_col, 255, 'rgb$ red')

    call clear_screen$()
    call clear_screen()
    call set_line_width$(2)
    call set_line_width(1)
    call set_line_style$(0)
    call set_line_style(1)
    dashes = [4.0_c_double, 2.0_c_double]
    call set_dash_array$(dashes, 2)
    call set_dash_array(dashes, 0)

    call draw_line_between$(0, 0, 50, 50, red_col)
    call draw_line_between(0, 10, 50, 10, blue_col)
    call draw_rectangle$(5, 5, 25, 25, red_col)
    call draw_rectangle(10, 10, 30, 30, blue_col)
    call draw_filled_rectangle$(40, 40, 60, 60, green_col)
    call draw_filled_rectangle(45, 45, 55, 55, green_col)
    call draw_ellipse$(100, 100, 20, 15, red_col)
    call draw_ellipse(100, 100, 10, 10, blue_col)
    call draw_filled_ellipse$(150, 100, 15, 15, green_col)
    call draw_filled_ellipse(150, 100, 10, 10, green_col)

    ix = [10, 20, 30, 40]
    iy = [10, 30, 20, 40]
    bx = [10.0_c_double, 20.0_c_double, 30.0_c_double, 40.0_c_double]
    by = [10.0_c_double, 30.0_c_double, 20.0_c_double, 40.0_c_double]
    call draw_polyline$(ix, iy, 4, red_col)
    call draw_filled_polygon$(ix, iy, 4, green_col)
    call draw_bezier$(ix, iy, 4, blue_col)
    call draw_filled_beziersd$(bx, by, 4, blue_col)
    call draw_characters$('ClearWin 2D', 10, 10, red_col)
    call draw_characters('Alias 2D', 10, 25, blue_col)

    call draw_point$(12, 14, rgb$(10, 20, 30))
    call get_point$(12, 14, px_rgb)
    call ftn_assert_eq_int(px_rgb, 10 + 20 * 256 + 30 * 65536, 'draw_point$/get_point$ match')
    call draw_point(13, 14, rgb(1, 2, 3))
    call get_rgb_value$(13, 14, px_rgb)
    call ftn_assert_eq_int(px_rgb, 1 + 2 * 256 + 3 * 65536, 'get_rgb_value$ match')

    call get_graphical_resolution$(rw, rh)
    call ftn_assert_true(rw > 0 .and. rh > 0, 'get_graphical_resolution$ positive')

    call write_graphics_to_bmp$(ftn_tmp_path('ofui_ftn_p10.bmp'), err)
    call ftn_assert_eq_int(err, 0, 'write_graphics_to_bmp$ ok')
    hbmp = import_bmp$(ftn_tmp_path('ofui_ftn_p10.bmp'), err)
    call ftn_assert_eq_int(err, 0, 'import_bmp$ ok')
    call export_bmp$(hbmp, ftn_tmp_path('ofui_ftn_p10.bmp'), err)
    call ftn_assert_eq_int(err, 0, 'export_bmp$ ok')
    hbmp = import_bmp(ftn_tmp_path('no_such_ofui_p10.bmp'), err)
    call ftn_assert_eq_int(err, 1, 'missing bmp returns err=1')

    open(newunit=u, file=ftn_tmp_path('ofui_ftn_p10.bmp'), status='old', iostat=ios)
    if (ios == 0) close(u, status='delete')

    call ftn_test_summary()
end program test_phase10_graphics
