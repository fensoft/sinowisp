kb_dir = meson.current_source_dir()

keyboards += {
    'eyooso-z11' : {
        'dir' : kb_dir,
        'platform' : 'sh68f90',
        'icp_part' : 'sh68f90a',  # the part name sinodude programs it as, over ICP
        'src' : files(
            'user_matrix.c',
            'user_init.c',
            'user_sleep.c',
            'kb.c',
        ),
        'boot_src' : files('user_matrix.c', 'user_init.c'),
        'layouts' : {
            'default' : {
                'dir' : kb_dir / 'layouts/default',
                'src' : files(
                    'layouts/default/indicators.c',
                    'layouts/default/layout.c',
                ),
            },
        },
        'options' : {
            'vendor_id' : '0x258a',
            'product_id' : '0x002a',
            'led_rows' : '5',
            'led_cols' : '14',
            'led_cx2' : '13',
            'led_cy2' : '4',
        },
    },
}

# REV_2001 has the Z11 column/PWM mapping; omit unpopulated stock row 0.
# No boot_src: only build an application for the original 7B00 ISP.
z11 = keyboards['eyooso-z11']
keyboards += {
    'apayado-k61' : {
        'dir' : kb_dir,
        'platform' : 'sh68f903a',
        'src' : z11['src'],
        'options' : z11['options'] + {
            'product_id' : '0x013b',
            'product' : 'SMK APAYADO K61',
            'isp_device' : 'dierya-dk68se',  # same VID/PID, geometry and ISP, not the same layout
        },
        'layouts' : {
            'default' : {
                'dir' : kb_dir / 'layouts/apayado-k61',
                'src' : files('layouts/default/indicators.c', 'layouts/apayado-k61/layout.c'),
                'args' : ['-DAPAYADO_K61=1'],
            },
        },
    },
}
