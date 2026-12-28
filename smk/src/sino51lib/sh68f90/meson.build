platforms += {
    'sh68f90' : {
        'dir' : meson.current_source_dir(),
        'example_core' : files('clock.c', 'peripherals.c'),
        'example_usbhw' : files('usbhw.c'),
        'example_systick' : files('systick.c'),
        'example_power' : files('power.c', 'extint.c'),
        'boot_core' : src_flash + files('clock.c', 'peripherals.c'),
        'src' : src_flash + files(
            'clock.c',
            'diag_info.c',
            'usbhw.c',
            'peripherals.c',
            'power.c',
            'extint.c',
            'systick.c',
        ) + src_pwm,
        'flash_size' : 65536,
        'bootloader_size' : 4096,
        'sector_size' : 512,
        'isp_page_size' : 2048,
        'ea_bit' : 0xaf,
        'xram_size' : 4096,
        'freq_sys' : 24000000,
        'settings_store' : 'flash',
    },
}

# The K61 dump uses the same GPIO, PWM, Timer2, SSP and USB register
# layout, but clears 4 KiB of XRAM and jumps to the vendor ISP at 7B00.
platforms += {
    'sh68f903a' : platforms['sh68f90'] + {
        'flash_size' : 32768,
        'args' : ['-DSH68F903A=1'],
    },
}
