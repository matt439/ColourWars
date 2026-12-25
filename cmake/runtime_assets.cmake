# The reviewed runtime content shared by development staging and Release.
# Never copy a content directory wholesale: it may contain private audio,
# editable source art, historical assets and asset-building tools.
set(COLOURWARS_RUNTIME_ASSETS
    manifest.json
    tuning.json
    presentation.json
    locales/locales.json
    locales/qps-ploc.json
    fonts/courier_prime_bold_16.spritefont
    fonts/lato_black_24.spritefont
    fonts/lato_black_36.spritefont
    fonts/lato_black_48.spritefont
    fonts/lato_black_72.spritefont
    fonts/lato_black_144.spritefont
    fonts/bowlby_one_144.spritefont
    textures/sprite_sheet_1.dds
    textures/sprite_sheet_1.json
    textures/painter.png
    textures/painter.json
    textures/weapon_paint.png
    textures/weapon_paint.json
    textures/paint_fx.png
    textures/paint_fx.json
    textures/terrain.png
    textures/terrain.json
    levels/king_of_the_hill.json
    levels/turbulence.json
    levels/close_quarters.json
    levels/movement_course.json
    levels/crossfeed.json
    levels/press_tower.json
    levels/sluice_works.json
    sounds/paint_exe.json
    sounds/paint_exe.xwb
    music/music.close_quarters.ogg
    music/music.crossfeed.ogg
    music/music.hurry_up.ogg
    music/music.king_of_the_hill.ogg
    music/music.menu.ogg
    music/music.results.ogg
    music/music.turbulence.ogg
    levels/turbulence_blockout.json
    levels/turbulence_mover_trial.json
    levels/turbulence_slab_trial.json
    levels/turbulence_ferry_trial.json
    levels/turbulence_gate_trial.json
    levels/turbulence_lift_trial.json
    levels/turbulence_paint_lift_trial.json
    levels/turbulence_fill_trial.json
)

# Only these directories belong to the staging mirror. Root files such as
# executables, DLLs and developer captures must never be removed by staging.
set(COLOURWARS_RUNTIME_DIRECTORIES fonts textures levels sounds music locales)
set(COLOURWARS_OPTIONAL_RUNTIME_ASSETS
    sounds/paint_exe.xwb
    music/music.close_quarters.ogg
    music/music.crossfeed.ogg
    music/music.hurry_up.ogg
    music/music.king_of_the_hill.ogg
    music/music.menu.ogg
    music/music.results.ogg
    music/music.turbulence.ogg
)
