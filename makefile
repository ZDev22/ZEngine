COMPILEFLAGS += -march=native -mtune=native -Ofast -flto -fomit-frame-pointer -fprefetch-loop-arrays -fno-semantic-interposition -fno-plt -fno-stack-protector -fipa-pta -fipa-icf -fira-loop-pressure -fira-region=all -fwhole-program -fvect-cost-model=unlimited -fsimd-cost-model=unlimited -Wall -Wextra -Wno-maybe-uninitialized -Wno-missing-field-initializers -DZENGINE_MAX_SPRITES=1000000 -DZENGINE_MAX_TEXTURES=100 -DTRACK_FPS
LDFLAGS += -lvulkan -lX11 -lXrandr -lXcursor -lXi -lpulse -lpulse-simple -lm -lpng
#COMPILEFLAGS += -O0 -g3 -Wall -Wextra -Wno-maybe-uninitialized -Wno-missing-field-initializers -DZENGINE_DEBUG -DZENGINE_ENABLE_VALIDATION_LAYERS -DTRACK_FPS -DZENGINE_MAX_SPRITES=1000000 -DZENGINE_MAX_TEXTURES=100
#LDFLAGS += -fsanitize=address -lvulkan -lX11 -lXrandr -lXcursor -lXi -lXext -lpulse -lpulse-simple -lm -lpng

CFLAGS += $(COMPILEFLAGS) -std=c99
CXXFLAGS += $(COMPILEFLAGS) -std=c++26 -fno-rtti

MAKEFLAGS := -j$(shell nproc)
all: bin/main postBuild


bin/main: $(patsubst %.c,bin/obj/%.o,$(shell find . -name '*.c')) $(patsubst %.cpp,bin/obj/%.o,$(shell find . -name '*.cpp'))
	@mkdir -p bin
	g++ $^ -o $@ $(LDFLAGS)

bin/obj/%.o: %.c
	@mkdir -p $(dir $@)
	gcc $(CFLAGS) -c $< -o $@
bin/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	g++ $(CXXFLAGS) -c $< -o $@

postBuild:
	@mkdir -p bin/assets
	cp -r src/assets/. bin/assets/
