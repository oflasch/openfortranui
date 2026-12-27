program test_phase10_graphics
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: px_rgb, ok

    call clear_graphics$(255, 255, 255)
    call clear_graphics(255, 255, 255)
    call set_pen$(255, 0, 0, 1)
    call set_pen(0, 0, 255, 1)
    call set_brush$(0, 200, 0)
    call set_brush(0, 200, 0)

    call draw_line$(0, 0, 50, 50)
    call draw_line(0, 10, 50, 10)
    call draw_rectangle$(5, 5, 20, 20)
    call draw_rectangle(10, 10, 20, 20)
    call fill_rectangle$(40, 40, 20, 20)
    call fill_rectangle(45, 45, 10, 10)
    call draw_ellipse$(100, 100, 20, 15)
    call draw_ellipse(100, 100, 10, 10)
    call fill_ellipse$(150, 100, 15, 15)
    call fill_ellipse(150, 100, 10, 10)
    call draw_text$(10, 10, 'ClearWin 2D')
    call draw_text(10, 25, 'Alias 2D')

    call set_pixel$(12, 14, 10, 20, 30)
    px_rgb = get_pixel$(12, 14)
    call ftn_assert_eq_int(px_rgb, 10 + 20 * 256 + 30 * 65536, 'set_pixel$/get_pixel$ match')
    call set_pixel(13, 14, 1, 2, 3)
    call ftn_assert_eq_int(get_pixel(13, 14), 1 + 2 * 256 + 3 * 65536, 'set_pixel/get_pixel alias match')

    ok = export_bitmap$('/tmp/ofui_ftn_p10.bmp')
    call ftn_assert_eq_int(ok, 1, 'export_bitmap$ succeeded')
    ok = import_bitmap$('/tmp/ofui_ftn_p10.bmp')
    call ftn_assert_eq_int(ok, 1, 'import_bitmap$ succeeded')
    ok = export_bitmap('/tmp/ofui_ftn_p10.bmp')
    call ftn_assert_eq_int(ok, 1, 'export_bitmap alias succeeded')
    ok = import_bitmap('/tmp/ofui_ftn_p10.bmp')
    call ftn_assert_eq_int(ok, 1, 'import_bitmap alias succeeded')
    call ftn_assert_eq_int(import_bitmap('/tmp/no_such_ofui_p10.bmp'), 0, 'missing bmp returns 0')

    call ftn_test_summary()
end program test_phase10_graphics
