module ofui_core_mod
    use iso_c_binding, only: c_int32_t
    implicit none
    private
    public :: ofui_version$, ofui_version, ofui_headless_ready$, ofui_headless_ready

    interface
        integer(c_int32_t) function c_ofui_version_number() bind(c, name='ofui_version_number')
            import c_int32_t
        end function c_ofui_version_number

        integer(c_int32_t) function c_ofui_headless_ready() bind(c, name='ofui_headless_ready_c')
            import c_int32_t
        end function c_ofui_headless_ready
    end interface
contains
    integer function ofui_version$()
        ofui_version$ = int(c_ofui_version_number())
    end function ofui_version$

    integer function ofui_version()
        ofui_version = ofui_version$()
    end function ofui_version

    integer function ofui_headless_ready$()
        ofui_headless_ready$ = int(c_ofui_headless_ready())
    end function ofui_headless_ready$

    integer function ofui_headless_ready()
        ofui_headless_ready = ofui_headless_ready$()
    end function ofui_headless_ready
end module ofui_core_mod
