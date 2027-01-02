cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
  endif()
endif()

project(san-ferro C CXX)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "San Ferro")
set(VITA_TITLEID  "SNFR00001")
set(VITA_VERSION  "01.00")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -ffast-math -Wall -Werror=return-type -Wno-misleading-indentation")
set(SF_PAD 0 CACHE STRING "bytes of nothing after the code: see the build step in .github/workflows/build.yml")

# the number-crunching files: worth the extra code size to have the loops run four lanes wide
set_source_files_properties(src/cast.cpp src/model.cpp src/render.cpp src/weather.cpp src/fx.cpp PROPERTIES COMPILE_OPTIONS "-O3")

add_executable(${PROJECT_NAME}
  src/main.cpp src/render.cpp src/citymap.cpp src/world.cpp src/model.cpp src/vehicle.cpp src/saddle.cpp
  src/traffic.cpp src/cast.cpp src/par.cpp src/shade.cpp src/fetch.cpp src/squeeze.cpp src/mapicons.cpp src/boot.cpp src/saves.cpp src/sysdlg.cpp src/wear.cpp src/guide.cpp src/taxi.cpp src/rideme.cpp src/beat.cpp src/sideshow.cpp
  src/peds.cpp src/police.cpp src/fx.cpp src/weapons.cpp src/arms.cpp src/wham.cpp src/tread.cpp src/web.cpp src/pit.cpp src/kirby.cpp src/econ.cpp src/prop.cpp src/ui.cpp src/jobs.cpp src/rob.cpp src/crew.cpp src/wheels.cpp src/tutorial.cpp src/act.cpp src/controls.cpp src/flow.cpp src/events.cpp src/story.cpp src/stage.cpp src/gps.cpp src/farm.cpp src/sets.cpp src/texts.cpp src/errands.cpp src/ledger.cpp src/phone.cpp src/cine.cpp src/walkin.cpp src/club.cpp src/spot.cpp
  src/look.cpp src/sneak.cpp src/wires.cpp src/moves.cpp src/comic.cpp src/tattoo.cpp src/extras.cpp src/biz.cpp src/cable.cpp src/boats.cpp src/gangs.cpp src/bags.cpp src/home.cpp src/wallet.cpp src/heists.cpp src/gas.cpp src/mart.cpp src/audio.cpp src/radio.cpp src/weather.cpp src/town.cpp src/townart.cpp src/platform_vita.cpp)

set_source_files_properties(src/platform_vita.cpp PROPERTIES COMPILE_DEFINITIONS SF_PAD=${SF_PAD})
target_link_libraries(${PROJECT_NAME}
  vitaGL vitashark SceShaccCgExt mathneon taihen_stub SceShaccCg_stub
  SceKernelDmacMgr_stub SceGxm_stub SceDisplay_stub SceCtrl_stub SceTouch_stub
  SceAppMgr_stub SceAppUtil_stub SceCommonDialog_stub SceIme_stub SceSysmodule_stub
  SceIofilemgr_stub ScePower_stub SceRtc_stub SceAudio_stub SceLibKernel_stub SceKernelThreadMgr_stub
  pthread stdc++ m)

vita_create_self(eboot.bin ${PROJECT_NAME} UNSAFE)
vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/pic0.png sce_sys/pic0.png
  FILE packed/boot.bin assets/boot.bin
  FILE packed/plan.bin assets/plan.bin
  FILE packed/save.bin assets/save.bin
  FILE assets/slot/0.png assets/slot/0.png
  FILE assets/slot/1.png assets/slot/1.png
  FILE assets/slot/2.png assets/slot/2.png
  FILE assets/slot/3.png assets/slot/3.png
  FILE assets/slot/4.png assets/slot/4.png
  FILE assets/slot/5.png assets/slot/5.png
  FILE assets/slot/6.png assets/slot/6.png
  FILE assets/slot/7.png assets/slot/7.png
  FILE assets/slot/8.png assets/slot/8.png
  FILE packed/wear.bin assets/wear.bin
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
  FILE packed/neato.mdl assets/neato.mdl
  FILE packed/cast.bin assets/cast.bin
  FILE packed/kirby.bin assets/kirby.bin
  FILE packed/nyx.mdl assets/nyx.mdl
  FILE packed/val.mdl assets/val.mdl
  FILE packed/font.bin assets/font.bin
  FILE packed/tex.bin assets/tex.bin
  FILE packed/pix.bin assets/pix.bin
  FILE packed/stage.bin assets/stage.bin
  FILE assets/signs.bin assets/signs.bin
  FILE assets/snd.bin assets/snd.bin
  FILE assets/radio.bin assets/radio.bin
)
