program test_phase06_controls_ext
    use clearwin
    use ofui_ftn_test
    implicit none

    call set_progress$(10, 65)
    call set_progress(10, 80)

    call set_slider_value$(20, 42)
    call ftn_assert_eq_int(get_slider_value$(20), 42, 'get_slider_value$ returns 42')
    call set_slider_value(20, 75)
    call ftn_assert_eq_int(get_slider_value(20), 75, 'get_slider_value alias returns 75')

    call list_add_item$(30, 'First')
    call list_add_item(30, 'Second')
    call list_set_selection$(30, 2)
    call ftn_assert_eq_int(list_get_selection$(30), 2, 'list_get_selection$ returns 2')
    call list_set_selection(30, 1)
    call ftn_assert_eq_int(list_get_selection(30), 1, 'list_get_selection alias returns 1')

    call ftn_test_summary()
end program test_phase06_controls_ext
