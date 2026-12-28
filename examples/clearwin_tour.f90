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
    integer           :: n_samples  = 120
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

    ! Open the main ClearWin+ window (fixed-size dialog matching Windows ClearWin+ defaults)
    rc = winio$( &
        '%ca[OpenFortranUI - ClearWin+ Fortran 95 Tour]%sz[600,660]' // &
        '%mn[&File[&Plot Wave,&Export SVG & WAV,-,E&xit],&Tools[&2D Canvas,&Edit Notes,&Reset Defaults,&About]]' // &
        '%mb[Plot,Canvas,Notes,Export]%sb' // &
        '%cn%bf%tc[blue]OpenFortranUI ClearWin+ Interactive Tour%`bf%`tc%nl%nl' // &
        '%ob[Damped Oscillator Parameters]' // &
        'Title:     %24rs%nl' // &
        'Freq (Hz): %fl[0.25,5.0]%.2rf   Damping: %fl[0.0,3.0]%.2rf%nl' // &
        'Samples:   %il[24,200]%rd     %`rb[Show Gridlines]%nl' // &
        'Style:     %rb[Lines]  %rb[Curves]  %rb[Columns]%nl' // &
        'Progress:  %br' // &
        '%cb%nl' // &
        '%ob[Live Scientific Plot (%pl) & LaTeX Equation (%eq)]' // &
        '%eq[\int_0^\infty e^{-\gamma t}\cos(\omega t)\,dt = \frac{\gamma}{\gamma^2+\omega^2}]%nl' // &
        '%pl[520,230,title="Damped Oscillator (f=2.00 Hz | g=0.35 | N=120)",x_axis="Sample (0..1 s)",y_axis=Amplitude,x_sigfigs=4,y_sigfigs=3,frame,gridlines]' // &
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

    ! Compute y(t) = exp(-damping * t) * cos(2 * pi * freq * t) over t in [0, 1] s
    ! With N >= 24 and freq <= 5 Hz, Nyquist >= 11.5 Hz -> zero aliasing
    subroutine compute_waveform()
        integer :: k, count_n
        real(kind=8), parameter :: two_pi = 6.2831853071795864769d0
        real(kind=8) :: t

        count_n = max(24, min(200, n_samples))
        n_samples = count_n
        do k = 1, count_n
            t = dble(k - 1) / dble(count_n - 1)
            y_wave(k) = exp(-damping * t) * cos(two_pi * freq * t)
        end do
    end subroutine compute_waveform

    ! Push current Fortran parameters into SIMPLEPLOT (%pl) options via winop$
    subroutine configure_plot_options()
        character(len=96) :: full_title

        write (full_title, '(A,A,F0.2,A,F0.2,A,I0,A)') &
            trim(plot_title), ' (f=', freq, ' Hz | g=', damping, ' | N=', n_samples, ')'
        call winop_str$('title', trim(full_title))
        call winop_str$('x_axis', 'Sample (0..1 s)')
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
        call winop_int$('x_sigfigs', 4)
        call winop_int$('y_sigfigs', 3)
        call progress_bar$(0.5)
    end subroutine configure_plot_options

    ! --- Pure Fortran 95 Callbacks (no iso_c_binding, no bind(c)) -------------

    integer function on_plot()
        character(len=96) :: status_msg

        call compute_waveform()
        call window_update$(freq)
        call configure_plot_options()
        call plot_redraw$()
        call progress_bar$(1.0)
        write (status_msg, '(A,F0.2,A,F0.2,A,I0)') &
            'f=', freq, ' Hz  g=', damping, '  N=', n_samples
        call set_status_text$(0_8, 0, trim(status_msg))
        on_plot = 1
    end function on_plot

    integer function on_reset()
        plot_title = 'Damped Oscillator'
        freq = 2.0d0
        damping = 0.35d0
        n_samples = 120
        show_grid = .true.
        link_mode = 2
        call window_update$(plot_title)
        call compute_waveform()
        call configure_plot_options()
        call plot_redraw$()
        call set_status_text$(0_8, 0, 'Reset: f=2.00 Hz  g=0.35  N=120')
        on_reset = 1
    end function on_reset

    integer function on_draw_canvas()
        integer :: err, w, h, k
        integer :: star_x(10), star_y(10)
        integer :: liss_x(90), liss_y(90)
        integer :: bez_x(4), bez_y(4)
        real(kind=8), parameter :: pi = 3.14159265358979323846d0
        real(kind=8) :: ang, rad, t
        integer :: gx, gx1, gx2, r_col, g_col, b_col

        call get_graphical_resolution$(w, h)
        call clear_screen$()

        ! Outer border frame
        call set_line_width$(2)
        call set_line_style$(0)
        call draw_rectangle$(8, 8, w - 8, h - 8, rgb$(30, 60, 120))
        call set_line_width$(1)

        ! Panel 1 (left): Shaded box + LaTeX quadratic formula + cubic Bezier ribbon
        call draw_filled_rectangle$(18, 16, 178, h - 48, rgb$(236, 244, 255))
        call draw_rectangle$(18, 16, 178, h - 48, rgb$(160, 190, 230))
        call draw_characters$('LATEX + BEZIER', 26, 22, rgb$(30, 60, 120))
        err = import_tex_object$('\frac{-b \pm \sqrt{b^2-4ac}}{2a}', 28, 42)
        bez_x = (/ 28, 72, 126, 168 /)
        bez_y = (/ h - 58, h - 110, h - 50, h - 88 /)
        call set_line_width$(2)
        call draw_bezier$(bez_x, bez_y, 4, rgb$(180, 40, 140))
        call set_line_width$(1)
        call set_line_style$(2)
        call draw_polyline$(bez_x, bez_y, 4, rgb$(130, 150, 180))
        call set_line_style$(0)

        ! Panel 2 (center): Filled polygon star + flood-filled ellipse + line styles
        call draw_rectangle$(188, 16, 344, h - 48, rgb$(200, 208, 220))
        call draw_characters$('POLYGON & STYLES', 196, 22, rgb$(30, 60, 120))
        do k = 1, 10
            ang = -0.5d0 * pi + dble(k - 1) * pi / 5.0d0
            if (mod(k, 2) == 1) then
                rad = 36.0d0
            else
                rad = 15.0d0
            end if
            star_x(k) = 234 + nint(rad * cos(ang))
            star_y(k) = 82 + nint(rad * sin(ang))
        end do
        call draw_filled_polygon$(star_x, star_y, 10, rgb$(245, 196, 65))
        call draw_polyline$(star_x, star_y, 10, rgb$(150, 95, 15))
        call draw_line_between$(star_x(10), star_y(10), star_x(1), star_y(1), rgb$(150, 95, 15))

        ! Flood-filled ellipse beside star
        call draw_ellipse$(308, 82, 26, 30, rgb$(180, 40, 40))
        call fill_surface$(308, 82, rgb$(255, 255, 255), rgb$(255, 210, 210))

        ! Line styles showcase: solid thick, dashed, dotted
        call set_line_width$(3)
        call set_line_style$(0)
        call draw_line_between$(198, h - 90, 334, h - 90, rgb$(30, 90, 170))
        call set_line_width$(2)
        call set_line_style$(1)
        call draw_line_between$(198, h - 74, 334, h - 74, rgb$(20, 130, 70))
        call set_line_style$(2)
        call draw_line_between$(198, h - 58, 334, h - 58, rgb$(180, 50, 50))
        call set_line_width$(1)
        call set_line_style$(0)

        ! Panel 3 (right): Parametric Lissajous polyline figure
        call draw_filled_rectangle$(354, 16, w - 18, h - 48, rgb$(250, 252, 255))
        call draw_rectangle$(354, 16, w - 18, h - 48, rgb$(200, 208, 220))
        call draw_characters$('LISSAJOUS 3:2', 364, 22, rgb$(30, 60, 120))
        do k = 1, 90
            t = 2.0d0 * pi * dble(k - 1) / 89.0d0
            liss_x(k) = (354 + w - 18) / 2 + nint(52.0d0 * sin(3.0d0 * t + 0.4d0))
            liss_y(k) = (40 + h - 52) / 2 + nint(52.0d0 * sin(2.0d0 * t))
        end do
        call set_line_width$(2)
        call draw_polyline$(liss_x, liss_y, 90, rgb$(20, 120, 150))
        call set_line_width$(1)

        ! Bottom RGB spectrum gradient strip & caption (clear breathing room above border)
        gx1 = 18
        gx2 = w - 18
        do gx = gx1, gx2
            t = dble(gx - gx1) / dble(max(1, gx2 - gx1))
            r_col = nint(255.0d0 * max(0.0d0, min(1.0d0, 1.5d0 - abs(4.0d0 * t - 3.0d0))))
            g_col = nint(255.0d0 * max(0.0d0, min(1.0d0, 1.5d0 - abs(4.0d0 * t - 2.0d0))))
            b_col = nint(255.0d0 * max(0.0d0, min(1.0d0, 1.5d0 - abs(4.0d0 * t - 1.0d0))))
            call draw_line_between$(gx, h - 40, gx, h - 32, rgb$(r_col, g_col, b_col))
        end do
        call draw_characters$('CLEARWIN+ 2D GRAPHICS GALLERY (BMP / PCX EXPORTED)', 22, h - 28, rgb$(40, 40, 40))
        call perform_graphics_update$()

        ! Export snapshot to BMP and PCX in system temp dir (clean up in headless mode)
        call write_graphics_to_bmp$(temp_file_path('ofui_tour_canvas.bmp'), err)
        call write_graphics_to_pcx$(temp_file_path('ofui_tour_canvas.pcx'), err)
        if (headless_mode) then
            call remove_temp_file(temp_file_path('ofui_tour_canvas.bmp'))
            call remove_temp_file(temp_file_path('ofui_tour_canvas.pcx'))
        end if
        call set_status_text$(0_8, 1, '2D Gallery drawn')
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
        st = open_svg$(temp_file_path('ofui_tour_vector.svg'), 320, 200)
        call draw_rectangle$(10, 10, 310, 190, rgb$(40, 80, 160))
        call draw_line_between$(10, 100, 310, 100, rgb$(180, 40, 40))
        call draw_ellipse$(160, 100, 70, 45, rgb$(30, 140, 60))
        call draw_characters$('OFUI VECTOR SVG', 85, 24, rgb$(20, 20, 20))
        st = close_svg$(1)

        ! 2. Export PDF via printer-to-file
        st = open_printer_to_file$(1, temp_file_path('ofui_tour_print.pdf'))
        st = close_printer$(1)

        ! 3. Synthesize a 440 Hz stereo 16-bit RIFF/WAV sample
        call set_sound_sample_rate$(22050)
        do k = 1, 64
            left_pcm(k)  = int(12000.0d0 * sin(two_pi * 440.0d0 * dble(k - 1) / 22050.0d0), kind=2)
            right_pcm(k) = left_pcm(k)
        end do
        call write_wav_file$(temp_file_path('ofui_tour_tone.wav'), 2, 64, left_pcm, right_pcm)

        ! 4. Copy summary string to clipboard
        st = copy_to_clipboard$('OpenFortranUI Tour Export Complete', 34, 1)

        if (headless_mode) then
            call remove_temp_file(temp_file_path('ofui_tour_vector.svg'))
            call remove_temp_file(temp_file_path('ofui_tour_print.pdf'))
            call remove_temp_file(temp_file_path('ofui_tour_tone.wav'))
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

    function temp_file_path(fname) result(path)
        character(len=*), intent(in) :: fname
        character(len=:), allocatable :: path
        character(len=256) :: dir
        integer :: st, ln
        call get_environment_variable('TMPDIR', dir, length=ln, status=st)
        if (st /= 0 .or. ln == 0) call get_environment_variable('TEMP', dir, length=ln, status=st)
        if (st /= 0 .or. ln == 0) call get_environment_variable('TMP', dir, length=ln, status=st)
        if (st /= 0 .or. ln == 0) then
            path = trim(fname)
        else if (dir(ln:ln) == '/' .or. dir(ln:ln) == '\') then
            path = dir(1:ln) // trim(fname)
        else
            path = dir(1:ln) // '/' // trim(fname)
        end if
    end function temp_file_path

    subroutine remove_temp_file(path)
        character(len=*), intent(in) :: path
        integer :: u, ios
        open(newunit=u, file=path, status='old', iostat=ios)
        if (ios == 0) close(u, status='delete')
    end subroutine remove_temp_file

end program clearwin_tour
