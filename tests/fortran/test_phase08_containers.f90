program test_phase08_containers
    use iso_c_binding, only: c_int64_t
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: nt
    integer(c_int64_t) :: h = 1_c_int64_t

    nt = new_tab$(2, 'Solver')
    call ftn_assert_true(nt >= 1, 'new_tab$ created tab')
    call ftn_assert_eq_int(current_tab$(), 2, 'current_tab$ returns 2')
    nt = new_tab(3, 'Results')
    call ftn_assert_eq_int(current_tab(), 3, 'current_tab alias returns 3')
    call set_tab_tooltip$(2, 'Solver settings')
    call set_tab_tooltip(3, 'Results view')
    call delete_tab$(3)
    call delete_tab(2)

    call see_propertysheet_page$(4)
    call ftn_assert_eq_int(current_tab$(), 4, 'see_propertysheet_page$ updated SHEET_NO')
    call see_propertysheet_page(1)
    call see_treeview_selection$(5)
    call see_treeview_selection(6)

    call add_hypertext$('Doc Body', 8, 'Doc Title')
    call ftn_assert_eq_str(clearwin_string$('CURRENT_TEXT_TITLE'), 'Doc Title', 'add_hypertext$ title')
    call change_hypertext$(h, 'Topic1')
    call ftn_assert_eq_str(clearwin_string('CURRENT_TEXT_ITEM'), 'Topic1', 'change_hypertext$ topic')
    call change_help_text$(h, 'Help summary')
    call change_help_text(h, 'Help summary 2')

    call ftn_test_summary()
end program test_phase08_containers
