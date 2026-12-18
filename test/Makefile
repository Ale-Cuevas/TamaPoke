# Tests de la logica del firmware en el PC (sin placa).
#   make        -> compila y ejecuta
#   make FILTER=evolve  -> solo los tests cuyo nombre contenga "evolve"
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -Wno-unused-parameter \
            -fno-omit-frame-pointer
# las capturas del acelerometro (test_steps.cpp / test_motion.cpp), con ruta
# absoluta para que el binario las encuentre se lance desde donde se lance
CXXFLAGS += -DTEST_IMU_DIR='"$(CURDIR)/data/imu"'
LDFLAGS  ?=
SRC_DIR  := ..
BUILD    := build
BIN      := $(BUILD)/tamapoke_tests

SOURCES := main.cpp shim/shim.cpp test_pet.cpp test_dex.cpp test_i18n.cpp test_blit.cpp test_batcurve.cpp test_power.cpp test_roundmask.cpp test_button.cpp \
           test_steps.cpp test_motion.cpp test_battle.cpp test_wind.cpp test_burnin.cpp test_fx.cpp test_ballgame.cpp test_gametime.cpp test_zengame.cpp test_dashgame.cpp test_swinggame.cpp test_combogame.cpp test_guardgame.cpp test_growth.cpp test_box.cpp test_eggs.cpp test_volume.cpp test_gifts.cpp test_stagereward.cpp test_stage.cpp test_yard_ui.cpp test_yard_bg.cpp test_yard_panels.cpp test_yard.cpp test_yard_spots.cpp test_eggtimer.cpp test_economy.cpp test_shop.cpp test_travel.cpp test_travel_ui.cpp test_encounter.cpp test_eggcolor.cpp test_home2.cpp test_food.cpp test_medals.cpp test_lure.cpp test_upgrades.cpp test_pal_perks.cpp test_pal_fx.cpp test_pals.cpp test_card_release.cpp test_furn_use.cpp test_drink.cpp test_eggs2.cpp test_boxeggs.cpp test_flashset.cpp test_imu_axes.cpp test_gesture.cpp test_pwrhold.cpp test_link.cpp test_playdate.cpp test_pvp.cpp \
           $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp

# La AMOLED-1.75C (-D BOARD_AMOLED_175C): su panel de 466 (marco, orbita) y el conjunto de especies de la
# flash (flashset.h). Solo los tests que dependen de la placa; el resto de la bateria es la de la 2.16
BIN175   := $(BUILD)/tamapoke_tests_175c
SOURCES175 := main.cpp shim/shim.cpp test_flashset.cpp test_roundmask.cpp test_burnin.cpp test_imu_axes.cpp \
              $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp
BOARD_HDRS := ../rowshift.h ../board.h ../board_amoled_216.h ../board_amoled_175c.h ../artset.h ../flashset.h ../flashset_rt.h

.PHONY: all run run175 clean asan
all: run run175

$(BIN): $(SOURCES) framework.h shim/Arduino.h shim/Preferences.h ../roundmask.h ../ui_frame.h $(BOARD_HDRS) ../button.h \
        ../steps.h ../motion.h imu_data.h ../battle.h ../stage.h ../link_proto.h ../playdate.h ../pvp.h ../dex.h ../wind.h ../burnin.h ../fx.h ../ballgame.h ../gametime.h ../zengame.h ../dashgame.h ../swinggame.h ../combogame.h ../guardgame.h ../growth.h ../box.h ../volume.h ../yard_ui.h ../yard_panels.h ../yardbg.h ../yard.h ../yard_spots.h ../eggtimer.h ../economy.h ../shop.h ../travel.h ../travel_ui.h ../encounter.h ../eggcolor.h ../pet.h ../petlife.h ../homerec.h ../food.h ../medals.h ../upgrade.h ../pal_perks.h ../upg_tiers.h ../tuning.h ../pal_fx.h ../pals.h ../card_release.h ../furn_use.h ../drink.h ../dexpage.h ../noart.h ../eggpick.h ../gesture.h ../pwrhold.h store_pull.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -o $@ $(SOURCES) $(LDFLAGS)

run: $(BIN)
	@./$(BIN) $(FILTER)

$(BIN175): $(BIN)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -DBOARD_AMOLED_175C -I shim -o $@ $(SOURCES175) $(LDFLAGS)

run175: $(BIN175)
	@./$(BIN175) $(FILTER)

# misma suite bajo AddressSanitizer + UBSan: caza desbordes e indices malos
asan: CXXFLAGS += -fsanitize=address,undefined -fno-sanitize-recover=all
asan: BIN := $(BUILD)/tamapoke_tests_asan
asan:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -o $(BUILD)/tamapoke_tests_asan $(SOURCES) $(LDFLAGS)
	@./$(BUILD)/tamapoke_tests_asan $(FILTER)

clean:
	rm -rf $(BUILD)
