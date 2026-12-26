# Optional, local CPU light-field rebuild after static geometry changes.
# The regular site build and the game never need a compiler or bake service.
include tools/measure/Makefile

LIGHT := build/web-light
LAYERS := -DHAVE_TERRAIN -DHAVE_ROADS -DHAVE_DISTRICTS -DHAVE_LANDMARKS \
          -DHAVE_LANDSCAPE -DHAVE_SIGNS -DHAVE_STREETLIFE
EXTRA := $(CITY)
CORES ?= 2
.PHONY: lighting
lighting: $(LIGHT)/groundlight.pgl $(LIGHT)/probes.prb
	node web/fields.mjs $(LIGHT) web/engine

$(LIGHT)/%/bake: tools/%/bake.cpp $(BASE) $(EXTRA) web/Lighting.mk
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -fopenmp $(LAYERS) -MMD -MP -MT $@ -c $< -o $@.o
	$(CXX) -fopenmp $@.o $(BASE) $(EXTRA) -o $@

$(LIGHT)/groundlight.pgl: $(LIGHT)/ambient/bake assets/pearl.map
	OMP_NUM_THREADS=$(CORES) $< assets/pearl.map $@.partial --cpu --final
	python3 tools/ambient/verify.py $@.partial
	mv $@.partial $@

$(LIGHT)/probes.prb: $(LIGHT)/probes/bake assets/pearl.map
	OMP_NUM_THREADS=$(CORES) $< assets/pearl.map $@.partial --cpu
	python3 tools/probes/coverage.py assets/pearl.map $@.partial
	mv $@.partial $@

.SECONDARY: $(LIGHT)/ambient/bake $(LIGHT)/probes/bake
-include $(EXTRA:.o=.d) $(LIGHT)/ambient/bake.d $(LIGHT)/probes/bake.d
