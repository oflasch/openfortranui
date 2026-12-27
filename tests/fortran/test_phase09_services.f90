program test_phase09_services
    use clearwin
    use ofui_ftn_test
    implicit none

    integer :: mb_ret, col_rgb
    character(len=64) :: fpath, clip_out, prof_out

    mb_ret = message_box$('Hello', 'OpenFortranUI', 0)
    call ftn_assert_eq_int(mb_ret, 1, 'message_box$ returns IDOK')
    call ftn_assert_eq_int(message_box('Hello', 'Alias', 1), 1, 'message_box alias returns IDOK')

    call get_file_name$('Open', fpath)
    call ftn_assert_eq_str(fpath, 'selected.txt', 'get_file_name$ returns path')
    call get_file_name('Open', fpath)
    call ftn_assert_eq_str(fpath, 'selected.txt', 'get_file_name alias')
    call get_filtered_file$('Open', '*.f90', fpath)
    call get_filtered_file('Open', '*.f90', fpath)
    call ftn_assert_eq_str(fpath, 'selected.txt', 'get_filtered_file matches')

    col_rgb = get_colour$(0)
    call ftn_assert_true(col_rgb > 0, 'get_colour$ returns packed RGB')
    call ftn_assert_eq_int(get_colour(0), col_rgb, 'get_colour alias matches')

    call copy_to_clipboard$('Fortran Clipboard')
    call paste_from_clipboard$(clip_out)
    call ftn_assert_eq_str(clip_out, 'Fortran Clipboard', 'clipboard $ round-trip')
    call copy_to_clipboard('Alias Clipboard')
    call paste_from_clipboard(clip_out)
    call ftn_assert_eq_str(clip_out, 'Alias Clipboard', 'clipboard alias round-trip')

    call set_timer$(1, 100)
    call kill_timer$(1)
    call set_timer(2, 200)
    call kill_timer(2)

    call play_sound$('beep.wav')
    call play_sound('beep.wav')

    call write_profile_string$('App', 'Key', 'Val1')
    call get_profile_string$('App', 'Key', 'Def', prof_out)
    call ftn_assert_eq_str(prof_out, 'Val1', 'profile $ round-trip')
    call write_profile_string('App', 'Key', 'Val2')
    call get_profile_string('App', 'Key', 'Def', prof_out)
    call ftn_assert_eq_str(prof_out, 'Val2', 'profile alias round-trip')

    call win_help$('docs.html', 'top')
    call win_help('docs.html', 'top')

    call ftn_test_summary()
end program test_phase09_services
