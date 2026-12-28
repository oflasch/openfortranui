! ==============================================================================
! OpenFortranUI — Interactive ClearWin+ Feature Tour (Idiomatic Fortran 95)
! ==============================================================================
!
! Demonstrates Milestone 1 ClearWin+ features on macOS (AppKit/Cocoa) and
! headless CI using clean, readable Fortran 95 with ZERO iso_c_binding or
! bind(c) boilerplate in user callbacks:
!   - Native menus (%mn), toolbars (%tt), status bars (%sb), grouping (%ob/%cb)
!   - Interactive controls bound to Fortran variables (%rs, %rf, %rd, %rb, %`rb,
!     %bt, %br) with range limits (%il, %fl) and named standard callbacks (EXIT)
!   - Live SIMPLEPLOT (%pl) scientific plotting with winop$ and plot_redraw$
!   - 2D canvas drawing (draw_*$, fill_surface$, rgb$), BMP/PCX/GIF export
!   - Multiline editor (%eb), clipboard, RIFF/WAV synthesis, SVG & PDF export
!   - Runtime inspection via clearwin_info$ / clearwin_string$
!
! Usage:
!   ./build/clearwin_tour             ! Launch live native macOS Cocoa GUI
!   ./build/clearwin_tour --headless  ! Run non-interactive CI smoke tour
! ==============================================================================
program clearwin_tour
    use clrwin
    implicit none

    ! --- Application state bound directly to ClearWin+ controls ---------------
    character(len=32) :: plot_title = 'Damped Oscillator'
    real(kind=8)      :: freq       = 2.0d0
    real(kind=8)      :: damping    = 0.35d0
    integer           :: n_samples  = 80
    logical           :: show_grid  = .true.
    integer           :: link_mode  = 2          ! 1=Lines, 2=Curves, 3=Columns
    real(kind=8)      :: y_wave(200)

    ! --- CLI flag & status variables ------------------------------------------
    logical           :: headless_mode
    integer           :: rc, i, n_args
    character(len=64) :: arg_str
    character(len=:), allocatable :: backend_name

    headless_mode = .false.
    n_args = command_argument_count()
    do i = 1, n_args
        call get_command_argument(i, arg_str)
        if (trim(arg_str) == '--headless') headless_mode = .true.
    end do

    ! Pre-compute the initial damped harmonic oscillator waveform
    call compute_waveform()
    call configure_plot_options()

    ! Seed the multiline %eb editor with sample engineering notes
    call insert_edit_string$('OpenFortranUI ClearWin+ Tour Notes')

    ! Open the main ClearWin+ window (modal on macOS Cocoa; immediate on headless)
    rc = winio$( &
        '%ca[OpenFortranUI - ClearWin+ Fortran 95 Tour]%sz[600,660]%ww[resizable]' // &
        '%mn[&File[&Plot Wave,&Export SVG & WAV,-,E&xit],&Tools[&2D Canvas,&Edit Notes,&Reset Defaults,&About]]' // &
        '%mb[Plot,Canvas,Notes,Export]%sb' // &
        '%cn%bf%tc[blue]OpenFortranUI ClearWin+ Interactive Tour%`bf%`tc%nl%nl' // &
        '%ob[Damped Oscillator Parameters]' // &
        'Title:     %24rs%nl' // &
        'Freq (Hz): %fl[0.5,10.0]%10.2rf   Damping: %fl[0.0,2.0]%10.2rf%nl' // &
        'Samples:   %il[16,200]%6rd     %`rb[Show Gridlines]%nl' // &
        'Style:     %rb[Lines]  %rb[Curves]  %rb[Columns]%nl' // &
        'Progress:  %br' // &
        '%cb%nl' // &
        '%ob[Live Scientific Plot (%pl) & LaTeX Equation (%eq)]' // &
        '%eq[\int_0^\infty e^{-\gamma t}\cos(\omega t)\,dt = \frac{\gamma}{\gamma^2+\omega^2}]%nl' // &
        '%pl[520,230,title=Damped Oscillator,x_axis=Sample,y_axis=Amplitude,frame,gridlines]' // &
        '%cb%nl' // &
        '%cn%bt[Reset Defaults]  %bt[About,ABOUT]  %bt[Quit,EXIT]', &
        ! Menu callbacks (7 leaf items in %mn)
        cw_cb_f95(on_plot), cw_cb_f95(on_export), cw_cb_f95(on_exit), &
        cw_cb_f95(on_draw_canvas), cw_cb_f95(on_editor), cw_cb_f95(on_reset), cw_cb_f95(on_about), &
        ! Top toolbar callbacks (4 buttons in %mb)
        cw_cb_f95(on_plot), cw_cb_f95(on_draw_canvas), &
        cw_cb_f95(on_editor), cw_cb_f95(on_export), &
        ! Bound parameter controls
        plot_title, freq, damping, n_samples, show_grid, &
        link_mode, link_mode, link_mode, &
        ! Bound %pl data array + live sample count variable
        y_wave, n_samples, &
        ! Bottom footer button callback (About & Quit use standard callbacks)
        cw_cb_f95(on_reset) )

    if (rc /= 1) then
        write (*, '(A,I0)') 'ERROR: winio$ failed with status=', rc
        error stop 1
    end if

    if (headless_mode) then
        ! Exercise every interactive callback deterministically in CI smoke mode
        rc = on_plot()
        rc = on_draw_canvas()
        rc = on_editor()
        rc = on_export()
        rc = on_about()
    end if

    backend_name = clearwin_string$('BACKEND_NAME')
    write (*, '(A,A,A,I0,A)') 'OpenFortranUI clearwin_tour completed (backend=', &
                              trim(backend_name), ', status=', rc, ')'

contains

    ! Compute y(t) = exp(-damping * t) * cos(2 * pi * freq * t)
    subroutine compute_waveform()
        integer :: k, count_n
        real(kind=8), parameter :: two_pi = 6.2831853071795864769d0
        real(kind=8) :: t

        count_n = max(16, min(200, n_samples))
        do k = 1, count_n
            t = 3.0d0 * dble(k - 1) / dble(count_n - 1)
            y_wave(k) = exp(-damping * t) * cos(two_pi * freq * t)
        end do
    end subroutine compute_waveform

    ! Push current Fortran parameters into SIMPLEPLOT (%pl) options via winop$
    subroutine configure_plot_options()
        call winop_str$('title', trim(plot_title))
        call winop_str$('x_axis', 'Time (s)')
        call winop_str$('y_axis', 'Amplitude')
        if (link_mode == 1) then
            call winop_str$('link', 'lines')
        else if (link_mode == 2) then
            call winop_str$('link', 'curves')
        else
            call winop_str$('link', 'columns')
        end if
        if (show_grid) then
            call winop_int$('gridlines', 1)
        else
            call winop_int$('gridlines', 0)
        end if
        call winop_int$('symbol', 11)
        call winop_int$('width', 2)
        call progress_bar$(0.5)
    end subroutine configure_plot_options

    ! --- Pure Fortran 95 Callbacks (no iso_c_binding, no bind(c)) -------------

    integer function on_plot()
        call compute_waveform()
        call configure_plot_options()
        call plot_redraw$()
        call progress_bar$(1.0)
        call set_status_text$(0_8, 0, 'Plotted: ' // trim(plot_title))
        on_plot = 1
    end function on_plot

    integer function on_reset()
        plot_title = 'Damped Oscillator'
        freq = 2.0d0
        damping = 0.35d0
        n_samples = 80
        show_grid = .true.
        link_mode = 2
        call window_update$(plot_title)
        call compute_waveform()
        call configure_plot_options()
        call plot_redraw$()
        call set_status_text$(0_8, 0, 'Parameters reset to defaults')
        on_reset = 1
    end function on_reset

    integer function on_draw_canvas()
        integer :: err, w, h

        call get_graphical_resolution$(w, h)
        call clear_screen$()
        call draw_rectangle$(12, 12, w - 12, h - 12, rgb$(30, 60, 120))
        call draw_filled_rectangle$(28, 28, w / 2, h - 56, rgb$(230, 240, 255))
        call draw_ellipse$((3 * w) / 4, h / 2 - 10, 56, 42, rgb$(180, 40, 40))
        call fill_surface$((3 * w) / 4, h / 2 - 10, rgb$(255, 255, 255), rgb$(255, 210, 210))
        call draw_line_between$(28, h - 42, w - 28, h - 42, rgb$(20, 120, 60))
        call draw_characters$('OPENFORTRANUI 2D CANVAS', 40, h - 32, rgb$(20, 20, 20))
        err = import_tex_object$('\frac{-b \pm \sqrt{b^2-4ac}}{2a}', 40, 44)
        call perform_graphics_update$()

        ! Export snapshot to BMP and PCX in /tmp (clean up in headless mode)
        call write_graphics_to_bmp$('/tmp/ofui_tour_canvas.bmp', err)
        call write_graphics_to_pcx$('/tmp/ofui_tour_canvas.pcx', err)
        if (headless_mode) then
            call remove_temp_file('/tmp/ofui_tour_canvas.bmp')
            call remove_temp_file('/tmp/ofui_tour_canvas.pcx')
        end if
        call set_status_text$(0_8, 1, 'Canvas drawn')
        on_draw_canvas = 1
    end function on_draw_canvas

    integer function on_editor()
        integer :: found, replaced, mrc
        character(len=128) :: text_out

        if (.not. headless_mode) then
            mrc = winio$('%ca[Engineering Notes (%eb)]%eb%nl%cn%bt[Close,EXIT]')
        end if
        call insert_edit_string$(' | Verified F95 Editor')
        found = find_edit_string$('Tour')
        if (found == 1) then
            replaced = find_replace_edit_string$('Tour', 'Showcase')
        end if
        call getedittext$(0_8, text_out)
        call edit_clipboard_copy$()
        call undo_edit_change$()
        call set_status_text$(0_8, 1, 'Editor updated')
        on_editor = 1
    end function on_editor

    integer function on_export()
        integer :: st, k
        integer(kind=2) :: left_pcm(64), right_pcm(64)
        real(kind=8), parameter :: two_pi = 6.2831853071795864769d0

        ! 1. Record and export a vector SVG drawing
        st = open_svg$('/tmp/ofui_tour_vector.svg', 320, 200)
        call draw_rectangle$(10, 10, 310, 190, rgb$(40, 80, 160))
        call draw_line_between$(10, 100, 310, 100, rgb$(180, 40, 40))
        call draw_ellipse$(160, 100, 70, 45, rgb$(30, 140, 60))
        call draw_characters$('OFUI VECTOR SVG', 85, 24, rgb$(20, 20, 20))
        st = close_svg$(1)

        ! 2. Export PDF via printer-to-file
        st = open_printer_to_file$(1, '/tmp/ofui_tour_print.pdf')
        st = close_printer$(1)

        ! 3. Synthesize a 440 Hz stereo 16-bit RIFF/WAV sample
        call set_sound_sample_rate$(22050)
        do k = 1, 64
            left_pcm(k)  = int(12000.0d0 * sin(two_pi * 440.0d0 * dble(k - 1) / 22050.0d0), kind=2)
            right_pcm(k) = left_pcm(k)
        end do
        call write_wav_file$('/tmp/ofui_tour_tone.wav', 2, 64, left_pcm, right_pcm)

        ! 4. Copy summary string to clipboard
        st = copy_to_clipboard$('OpenFortranUI Tour Export Complete', 34, 1)

        if (headless_mode) then
            call remove_temp_file('/tmp/ofui_tour_vector.svg')
            call remove_temp_file('/tmp/ofui_tour_print.pdf')
            call remove_temp_file('/tmp/ofui_tour_tone.wav')
        end if
        call set_status_text$(0_8, 2, 'Exported SVG, PDF, WAV')
        on_export = 1
    end function on_export

    integer function on_about()
        integer :: ver, mb_ret
        ver = clearwin_version$()
        if (.not. headless_mode) then
            mb_ret = winio$('%ca[About OpenFortranUI]%cn%bfOpenFortranUI%`bf%nl' // &
                            'Apache 2.0 clean-room ClearWin+ for Fortran 95%nl%nl' // &
                            '%cn%bt[OK,EXIT]')
        end if
        call set_status_text$(0_8, 2, 'ClearWin+ Compat Mode')
        if (ver > 0) on_about = 1
    end function on_about

    integer function on_exit()
        on_exit = 0
    end function on_exit

    subroutine remove_temp_file(path)
        character(len=*), intent(in) :: path
        integer :: u, ios
        open(newunit=u, file=path, status='old', iostat=ios)
        if (ios == 0) close(u, status='delete')
    end subroutine remove_temp_file

end program clearwin_tour
