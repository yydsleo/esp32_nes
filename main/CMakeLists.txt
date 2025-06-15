file(GLOB LVGL0 "../components/lvgl/src/core/*.c")
file(GLOB LVGL1 "../components/lvgl/src/hal/*.c")
file(GLOB LVGL2 "../components/lvgl/src/misc/*.c")
file(GLOB_RECURSE LVGL3 "../components/lvgl/src/draw/*.c")
file(GLOB LVGL4 "../components/lvgl/src/font/*.c")
file(GLOB_RECURSE LVGL5 "../components/lvgl/src/extra/*.c")
file(GLOB_RECURSE LVGL6 "../components/lvgl/src/widgets/*.c")
file(GLOB_RECURSE LVGL7 "../components/lvgl/demos/benchmark/*.c")
file(GLOB_RECURSE LVGL8 "../components/lvgl/demos/stress/*.c")
file(GLOB_RECURSE LVGL9 "../components/lvgl/demos/music/*.c")

file(GLOB_RECURSE INFONES  "../components/infones/*.c")

idf_component_register(SRCS
"main.c"
"tft.c"
"touch.c"
"sd.c"
# "xbox.c"
# "esp_hidd_prf_api.c"
# "hid_device_le_prf.c"
# "hid_dev.c"
# "gattc_profile.c"
${LVGL0}
${LVGL1}
${LVGL2}
${LVGL3}
${LVGL4}
${LVGL5}
${LVGL6}
${LVGL7}
${LVGL8}
${LVGL9}
../components/lvgl/examples/porting/lv_port_disp_template.c
../components/lvgl/examples/porting/lv_port_indev_template.c
# nes
${INFONES}
INCLUDE_DIRS
"."
"../components"
"../components/lvgl/examples/porting"
"../components/lvgl/src/core"
"../components/lvgl/src/draw"
"../components/lvgl/src/extra"
"../components/lvgl/src/font"
"../components/lvgl/src/gpu"
"../components/lvgl/src/hal"
"../components/lvgl/src/misc"
"../components/lvgl/demos/widgets"
"../components/lvgl/demos/benchmark"
"../components/lvgl/demos/stress"
"../components/lvgl/demos/widgets"
"../components/lvgl/demos/music"

# INFONES
"../components/infones/"
)

