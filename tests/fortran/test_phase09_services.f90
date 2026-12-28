program test_phase09_services
    use iso_c_binding, only: c_int16_t, c_int32_t, c_int64_t, c_double
    use clearwin
    use ofui_ftn_test
    implicit none

    integer(c_int32_t) :: col_rgb, ok, nbytes, custom(16), nc, ns, sr
    integer(c_int64_t) :: h, n64, wh
    integer(c_int16_t) :: lbuf(4), rbuf(4)
    logical :: ok_dir
    character(len=64) :: fname, fpath, clip_out, dir_out

    col_rgb = choose_colour$()
    call ftn_assert_true(col_rgb >= 0, 'choose_colour$ returns packed RGB')
    call ftn_assert_eq_int(choose_colour(), col_rgb, 'choose_colour alias matches')
    custom = 0
    call choose_colour_ex$(col_rgb, custom, 0)
    call choose_colour_ex(col_rgb, custom, 0)
    call choose_font$(col_rgb)
    call choose_font(col_rgb)

    call set_open_dialog_path$('/tmp')
    call set_open_dialog_path('/tmp')
    call get_filtered_file$('Open', fname, fpath, 'Fortran', '*.f90', 1, 1)
    call ftn_assert_eq_str(fname, 'selected.txt', 'get_filtered_file$ returns path')
    call get_filtered_file('Open', fname, fpath, 'Fortran', '*.f90', 1, 1)
    ok = get_multiple_filenames$('Open Multi', fpath)
    call ftn_assert_eq_int(ok, 1, 'get_multiple_filenames$ ok')
    ok = get_multiple_filenames('Open Multi', fpath)
    h = 0_c_int64_t
    ok_dir = browse_for_folder1$(h, 'Select Folder', dir_out, 0)
    call ftn_assert_true(ok_dir, 'browse_for_folder1$ true')
    ok_dir = browse_for_folder1(h, 'Select Folder', dir_out, 0)
    call ftn_assert_true(ok_dir, 'browse_for_folder1 alias true')
    ok = find_file$('/tmp', '*.f90', dummy_cb)
    ok = find_file('/tmp', '*.f90', dummy_cb)

    ok = copy_to_clipboard$('Fortran Clipboard', 17, 1)
    call ftn_assert_eq_int(ok, 1, 'copy_to_clipboard$ ok')
    nbytes = copy_from_clipboard$(clip_out, 64, 1)
    call ftn_assert_eq_str(clip_out, 'Fortran Clipboard', 'clipboard $ round-trip')
    call ftn_assert_eq_int(sizeof_clipboard_text$(), nbytes, 'sizeof_clipboard_text$')
    ok = copy_to_clipboard64$('Alias Clipboard', 15_c_int64_t, 1)
    nbytes = copy_from_clipboard64$(clip_out, 64_c_int64_t, 1)
    call ftn_assert_eq_str(clip_out, 'Alias Clipboard', 'clipboard64 $ round-trip')
    n64 = sizeof_clipboard_text64$()
    call ftn_assert_eq_int(int(n64), nbytes, 'sizeof_clipboard_text64$')

    call set_timer$(h, 0.1_c_double, dummy_cb)
    call change_timer_interval$(h, 0.2_c_double)
    call kill_timer$(h, dummy_cb)
    call set_timer(h, 0.0_c_double, dummy_cb)
    call change_timer_interval(h, 0.5_c_double)
    call kill_timer(h, dummy_cb)

    lbuf = 0_c_int16_t
    rbuf = 0_c_int16_t
    ok = play_sound$(lbuf, rbuf, 4)
    call ftn_assert_eq_int(ok, 1, 'play_sound$ ok')
    call ftn_assert_eq_int(sound_playing$(), 0, 'sound_playing$ 0')
    call set_sound_sample_rate$(22050)
    call ftn_assert_eq_int(sound_sample_rate$(), 22050, 'sound_sample_rate$ 22050')
    wh = open_wav_file_read$(ftn_tmp_path('in.wav'), nc, ns, sr)
    call wav_file_read$(wh, lbuf, rbuf, 4)
    call close_wav_file$(wh)
    wh = open_wav_file_write$(ftn_tmp_path('out.wav'), 2, 44100)
    call wav_file_write$(wh, lbuf, rbuf, 4)
    call close_wav_file$(wh)
    call write_wav_file$(ftn_tmp_path('out2.wav'), 2, 4, lbuf, rbuf)

    call ftn_test_summary()
contains
    integer(c_int32_t) function dummy_cb() bind(c)
        dummy_cb = 1_c_int32_t
    end function dummy_cb
end program test_phase09_services
