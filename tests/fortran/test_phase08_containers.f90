program test_phase08_containers
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: root_id, child_id
    character(len=32) :: val_out

    call set_tab$(2)
    call ftn_assert_eq_int(get_tab$(), 2, 'get_tab$ returns 2')
    call set_tab(3)
    call ftn_assert_eq_int(get_tab(), 3, 'get_tab alias returns 3')

    call grid_set_cell$(2, 3, '3.14159')
    call grid_get_cell$(2, 3, val_out)
    call ftn_assert_eq_str(val_out, '3.14159', 'grid_get_cell$ matches grid_set_cell$')
    call grid_set_cell(1, 1, 'Hello')
    call grid_get_cell(1, 1, val_out)
    call ftn_assert_eq_str(val_out, 'Hello', 'grid_get_cell alias matches')

    root_id = tree_add_node$(0, 'Workspace')
    call ftn_assert_true(root_id > 0, 'tree_add_node$ created root')
    child_id = tree_add_node(root_id, 'Solver')
    call ftn_assert_true(child_id > root_id, 'tree_add_node alias created child')
    call tree_expand$(root_id, 1)
    call tree_expand(root_id, 0)

    call ftn_test_summary()
end program test_phase08_containers
