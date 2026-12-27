program test_phase07_chrome
    use iso_c_binding, only: c_int32_t, c_int64_t
    use clearwin
    use ofui_ftn_test
    implicit none

    integer(c_int64_t) :: h = 1_c_int64_t

    call add_menu_item$(h, '&New', 1, 0, menu_cb)
    call add_menu_item(h, '&Open', 1, 1, menu_cb)
    call ftn_assert_eq_str(clearwin_string$('CURRENT_MENU_ITEM'), '&Open', 'add_menu_item updated CURRENT_MENU_ITEM')
    call remove_menu_item$(h)
    call remove_menu_item(h)
    call replace_enhanced_menu$(h, '%mn[&File[&Open]]')
    call replace_enhanced_menu(h, '%mn[&File[&Save]]')
    call replace_enhanced_popup_menu$(h, '%pm[&Copy]')
    call replace_enhanced_popup_menu(h, '%pm[&Paste]')
    call display_popup_menu$()
    call display_popup_menu()
    call set_status_text$(h, 0, 'Ready')
    call set_status_text(h, 0, 'Done')
    call add_accelerator$(h, 'Ctrl+O', menu_cb)
    call remove_accelerator$(h, 'Ctrl+O')
    call add_accelerator(h, 'Ctrl+S', menu_cb)
    call remove_accelerator(h, 'Ctrl+S')

    call ftn_test_summary()
contains
    integer(c_int32_t) function menu_cb() bind(c)
        menu_cb = 1_c_int32_t
    end function menu_cb
end program test_phase07_chrome
