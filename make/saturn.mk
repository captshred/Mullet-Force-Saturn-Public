JO_ENGINE_SRC_DIR = ../.deps/joengine/jo_engine
COMPILER_DIR = ../.deps/joengine/Compiler
SRCS = main.c arcade_hud.c input.c game.c music.c gallery.c street.c parallax.c animation_preview.c player_animation.c corporate_animation.c enemy_sprite_bank.c ricky_animation.c bruce.c roxie.c
MF_LEVEL2_WINGSUIT ?= 0
ifeq ($(MF_LEVEL2_WINGSUIT),1)
SRCS += wingsuit.c wingsuit_runtime.c wingsuit_audio.c
endif
ifeq ($(MF_EUGENE_COMBAT),1)
SRCS += arcade_hybrid.c stairwell_materials.c
endif
MF_PERFORMANCE_AUDIT ?= 0
ifeq ($(MF_PERFORMANCE_AUDIT),1)
SRCS += performance_audit.c
endif
JO_COMPILE_USING_SGL = 1
JO_COMPILE_WITH_FS_MODULE = 1
JO_COMPILE_WITH_AUDIO_MODULE = 1
JO_COMPILE_WITH_3D_MODULE = 0
JO_COMPILE_WITH_TGA_MODULE = 1
JO_COMPILE_WITH_DUAL_CPU_MODULE = 0
JO_COMPILE_WITH_RAM_CARD_MODULE = 0
JO_COMPILE_WITH_PRINTF_MODULE = 1
JO_DEBUG = 0
JO_NTSC = 1
include $(COMPILER_DIR)/COMMON/jo_engine_makefile
# Pinned SDK control-interface initialization, same driver as Jo/SGL.
LIBS += $(COMPILER_DIR)/COMMON/SGL_302j/LIB_ELF/LIBSND.A

# Same cooked-sector format as the proven Battle Beetle pipeline.
MKISOFS = genisoimage
MKISOFS_FLAGS = -quiet -sysid "SEGA SATURN" -volid "MULLET_FORCE" \
    -volset "MULLET_FORCE" -appid "MULLET_FORCE" \
    -generic-boot $(IPFILE) -full-iso9660-filenames -o $(TARGET2) $(ASSETS_DIR)

# Gameplay-only review switch; no new graphics resources.
MF_PUNCH_COMBO ?= 0
MF_FAST_RUNNING_BAT ?= 0
MF_JAB_COHESION ?= 0
MF_ATTACK_SEQUENCE ?= 0
MF_BAT_MOMENTUM ?= 0
MF_COMBAT_ANIMATION ?= 0
MF_RUNNING_BAT_VISUALS ?= 0
MF_RUN_BAT ?= 0
MF_DASH_ENABLED ?= 0
MF_DASH_PRESET ?= 17
CCFLAGS += -DMF_PUNCH_COMBO=$(MF_PUNCH_COMBO) -DMF_FAST_RUNNING_BAT=$(MF_FAST_RUNNING_BAT) -DMF_JAB_COHESION=$(MF_JAB_COHESION) -DMF_ATTACK_SEQUENCE=$(MF_ATTACK_SEQUENCE) -DMF_BAT_MOMENTUM=$(MF_BAT_MOMENTUM) -DMF_COMBAT_ANIMATION=$(MF_COMBAT_ANIMATION) -DMF_RUNNING_BAT_VISUALS=$(MF_RUNNING_BAT_VISUALS) -DMF_RUN_BAT=$(MF_RUN_BAT) -DMF_DASH_ENABLED=$(MF_DASH_ENABLED) -DMF_DASH_PRESET=$(MF_DASH_PRESET)

MF_LEVEL1_STAGE_CLEAR ?= 0
CCFLAGS += -DMF_LEVEL1_STAGE_CLEAR=$(MF_LEVEL1_STAGE_CLEAR)

CCFLAGS += -DMF_LEVEL2_WINGSUIT=$(MF_LEVEL2_WINGSUIT)

MF_ROXIE_COMBAT ?= 0
CCFLAGS += -DMF_ROXIE_COMBAT=$(MF_ROXIE_COMBAT)
MF_EUGENE_COMBAT ?= 0
CCFLAGS += -DMF_EUGENE_COMBAT=$(MF_EUGENE_COMBAT)
ifeq ($(MF_EUGENE_COMBAT),1)
# Game and enabled Jo modules format only integers and strings. Avoid linking
# Newlib's floating-point formatter into the combined arcade image.
# Drop unused out-of-line inline copies to leave room below the SGL boundary.
CCFLAGS += -DMF_ARCADE_HYBRID=1 -DMF_ARCADE_DEATH_VOCALS=1 -Dsprintf=siprintf -fno-keep-inline-functions
# Only the boot sprite consumers use the temporary sequential cache.
main.o animation_preview.o gallery.o ricky_animation.o: CCFLAGS += -Djo_sprite_add_tga=mf_boot_sprite
gallery.o input.o: CCFLAGS += -Os
main.o arcade_hybrid.o stairwell_materials.o: CCFLAGS += -Os
# Keep the mixed arcade renderer and HUD below the SGL high-WRAM boundary.
roxie.o arcade_hud.o music.o wingsuit_runtime.o wingsuit.o player_animation.o: CCFLAGS += -Os
bruce.o enemy_sprite_bank.o corporate_animation.o ricky_animation.o wingsuit_audio.o animation_preview.o street.o: CCFLAGS += -Os
endif

MF_DEV_MODE ?= 0
CCFLAGS += -DMF_DEV_MODE=$(MF_DEV_MODE)
MF_DEV_STAGE_SKIP ?= 0
CCFLAGS += -DMF_DEV_STAGE_SKIP=$(MF_DEV_STAGE_SKIP)

MF_RICKY_ENEMY ?= 0
MF_RICKY_FULL_ART ?= 0
CCFLAGS += -DMF_RICKY_ENEMY=$(MF_RICKY_ENEMY) -DMF_RICKY_FULL_ART=$(MF_RICKY_FULL_ART)

# Enable encounter progression on the complete Noah profile.
MF_LEVEL1_PROGRESSION ?= $(if $(filter 1,$(MF_NOAH_RUN)),1,0)
MF_RAT_BIRDS ?= $(MF_LEVEL1_PROGRESSION)
MF_MEGA_ARCADE ?= $(MF_LEVEL1_PROGRESSION)
CCFLAGS += -DMF_MEGA_ARCADE=$(MF_MEGA_ARCADE)
CCFLAGS += -DMF_LEVEL1_PROGRESSION=$(MF_LEVEL1_PROGRESSION) -DMF_RAT_BIRDS=$(MF_RAT_BIRDS)

MF_BRUCE_RUNTIME ?= 0
CCFLAGS += -DMF_BRUCE_RUNTIME=$(MF_BRUCE_RUNTIME) -DMF_BRUCE_SATURN
MF_VEHICLE_AMBUSH ?= 0
CCFLAGS += -DMF_VEHICLE_AMBUSH=$(MF_VEHICLE_AMBUSH)

ifeq ($(MF_PERFORMANCE_AUDIT),1)
CCFLAGS += -DMF_PERFORMANCE_AUDIT=1
endif

ifeq ($(MF_EUGENE_COMBAT),1)
# The expanded panorama shares the existing cache and heap. Shrink decoder code
# in the combined arcade profile while keeping the high-WRAM guard intact.
parallax.o game.o: CCFLAGS += -Os
endif
