program test_phase07_chrome
    use clearwin
    use ofui_ftn_test
    implicit none

    call enable_menu_item$(1, 0)
    call enable_menu_item(1, 1)
    call check_menu_item$(1, 1)
    call check_menu_item(1, 0)
    call set_menu_text$(1, '&New')
    call set_menu_text(1, '&Open')
    call popup_menu$(10, 20)
    call popup_menu(10, 20)
    call set_status_text$(0, 'Ready')
    call set_status_text(0, 'Done')

    call ftn_test_summary()
end program test_phase07_chrome
