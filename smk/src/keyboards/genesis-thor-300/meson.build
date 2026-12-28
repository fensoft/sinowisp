kb_dir = meson.current_source_dir()

keyboards += {
    'genesis-thor-300' : {
        'dir' : kb_dir,
        'platform' : 'sh68f881',
        'icp_part' : 'sh68f881',  # the part name sinodude programs it as, over ICP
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
            'product_id' : '0x001f',
            'led_rows' : '6',
            'led_cols' : '19',
            'led_cx2' : '17',
            'led_cy2' : '5',
        },
    },
}

# The 87-key Zero uses the same GPIO and monochrome driver. Stock scans
# four more columns for a numpad, but the TKL skips straight to P8.7 (GUI).
thor = keyboards['genesis-thor-300']
keyboards += {
    'zero-x51' : thor + {
        'options' : thor['options'] + {
            'product_id' : '0x001a',
            'isp_device' : 're-k70-byk800',  # Same VID/PID, SH68F881 and stock ISP
            'product' : 'SMK Zero X51',
        },
        'layouts' : {
            'default' : {
                'dir' : kb_dir / 'layouts/zero-x51',
                'src' : files('layouts/default/indicators.c', 'layouts/zero-x51/layout.c', 'layouts/zero-x51/profiles.c'),
                'args' : ['-DZERO_X51=1'],
            },
        },
    },
}
