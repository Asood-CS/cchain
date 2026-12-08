CFLAGS   ?= -Wall -Wextra -g -fsanitize=address,undefined
LDFLAGS  ?= -fsanitize=address,undefined

SECP_SRC := external/secp256k1
SECP_BLD := build/secp256k1
SECP_LIB := $(SECP_BLD)/lib/libsecp256k1.a
# Build for this machine's native arch (an Intel/Rosetta cmake would otherwise target x86_64)
ARCH     := $(shell uname -m)

CPPFLAGS += -I$(SECP_SRC)/include -I$(SECP_SRC)/examples
SRCS     := main.c wallet.c hash.c transaction.c utxo.c merkle.c block.c sha256.c
TARGET   := blockchain

.PHONY: all release secp256k1 clean distclean

all: $(TARGET)

# Optimised build without sanitizers: `make release`
release: CFLAGS  = -Wall -Wextra -O2
release: LDFLAGS =
release: clean $(TARGET)

$(TARGET): $(SRCS) $(wildcard *.h) $(SECP_LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SRCS) $(SECP_LIB) $(LDFLAGS) -o $@

secp256k1: $(SECP_LIB)

$(SECP_LIB):
	@test -f $(SECP_SRC)/CMakeLists.txt || git submodule update --init
	cmake -S $(SECP_SRC) -B $(SECP_BLD) \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_OSX_ARCHITECTURES=$(ARCH) \
		-DCMAKE_SYSTEM_PROCESSOR=$(ARCH) \
		-DBUILD_SHARED_LIBS=OFF \
		-DSECP256K1_BUILD_TESTS=OFF \
		-DSECP256K1_BUILD_EXHAUSTIVE_TESTS=OFF \
		-DSECP256K1_BUILD_BENCHMARK=OFF \
		-DSECP256K1_BUILD_EXAMPLES=OFF
	cmake --build $(SECP_BLD) -j

clean:
	rm -rf $(TARGET) $(TARGET).dSYM

distclean: clean
	rm -rf build
