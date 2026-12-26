# Reuse the expensive terrain furniture and vehicle diagnostics across the
# road survey and the endurance matrix. Run from the repository root.
DIR ?= build/measure-obj
CXX ?= c++
FLAGS := -std=c++23 -O3 -Isrc -ffp-contract=off -DPEARL_WORLD_MEASURE
WORLD := Map Roads Landmarks Signs SignsModels $(basename $(notdir $(wildcard src/Landscape*.cpp)))
BASE := $(addprefix $(DIR)/,$(addsuffix .o,$(WORLD)))
CITY := $(addprefix $(DIR)/,Terrain.o Districts.o StreetLife.o StreetLifeModels.o)
OBJECTS := $(BASE) $(CITY) $(DIR)/Motion.o $(DIR)/drive.o $(DIR)/lanes.o

.PHONY: all
all: $(DIR)/drive $(DIR)/lanes

$(DIR)/drive.o: FLAGS += -DPEARL_WHOLE_CITY
$(DIR)/drive: $(BASE) $(CITY) $(DIR)/Motion.o $(DIR)/drive.o
	$(CXX) -pthread $^ -o $@

# lanes.cpp includes Motion.cpp to exercise the fitted lanes and connectors.
$(DIR)/lanes: $(BASE) $(CITY) $(DIR)/lanes.o
	$(CXX) -pthread $^ -o $@

$(DIR)/lanes.o: FLAGS += -fno-access-control

vpath %.cpp src tools/measure
$(DIR)/%.o: %.cpp tools/measure/Makefile
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)
