# Run from the repository root. All portable engine modules run in the browser.
BUILD := build/web-obj
OUT := web/engine
STAGE := build/web-stage
LIGHT := build/web-light
CXX := em++
HOST_CXX ?= c++
FLAGS := -std=c++26 -O3 -fwasm-exceptions -Isrc -ffp-contract=off
OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(wildcard src/*.cpp) web/Bridge.cpp)
BLOCKS := $(addprefix $(BUILD)/src/,Map.o Terrain.o Roads.o Districts.o Landmarks.o)
LINK := --no-entry -sMODULARIZE -sEXPORT_ES6 -sEXPORT_NAME=Pearl -sENVIRONMENT=web,worker,node \
        -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sSTACK_SIZE=4MB -sFORCE_FILESYSTEM=1 \
        -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPF32,HEAPU32,FS -sMALLOC=dlmalloc

.PHONY: all objects recess
all: $(OUT)/pearl.mjs recess
objects: $(filter $(BUILD)/src/%,$(OBJS))
recess: $(OUT)/recess.pao

$(OUT)/pearl.mjs: $(OBJS) web/Makefile
	@mkdir -p $(@D) $(STAGE)
	@touch $(STAGE)/link-start
	$(CXX) $(FLAGS) $(LINK) $(OBJS) -o $(STAGE)/pearl.mjs
	@# An object edited during wasm-opt must still cause the next link.
	@touch -r $(STAGE)/link-start $(STAGE)/pearl.mjs
	@chmod 644 $(STAGE)/pearl.wasm $(STAGE)/pearl.mjs
	@mv $(STAGE)/pearl.wasm $(OUT)/
	@mv $(STAGE)/pearl.mjs $@

# Match the vertex positions (and hence mesh hashes) of the browser. Portable
# layers are built by em++ above. The ray tracer runs locally on the host CPU.
$(LIGHT)/export.cjs: tools/recess/export.cpp tools/recess/io.hpp $(BLOCKS) web/Makefile
	@mkdir -p $(@D)
	$(CXX) -std=c++26 -O1 -Isrc -fwasm-exceptions -ffp-contract=off $< $(BLOCKS) \
		-sNODERAWFS -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=4MB -sENVIRONMENT=node -o $@

$(LIGHT)/bake: tools/recess/bake.cpp $(wildcard tools/recess/*.hpp) tools/recess/build.sh
	@mkdir -p $(@D)
	CXX="$(HOST_CXX)" bash tools/recess/build.sh bake $@

$(LIGHT)/recess.mesh: $(LIGHT)/export.cjs assets/pearl.map
	node $< assets/pearl.map $@

$(LIGHT)/recess.pao: $(LIGHT)/recess.mesh $(LIGHT)/bake
	$(LIGHT)/bake $< $@.partial 2 128
	mv $@.partial $@

$(OUT)/recess.pao: $(LIGHT)/recess.pao
	@mkdir -p $(@D)
	@cp $< $@
	@chmod 644 $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -MMD -MP -c $< -o $@

-include $(OBJS:.o=.d)
