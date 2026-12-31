ifeq ($(OS),Windows_NT)
PLATFORM := windows
ARCH := $(if $(findstring ARM64,$(PROCESSOR_ARCHITECTURE)),arm64,amd64)
EXT := .exe
else
UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)
ARCH := $(if $(filter arm64 aarch64,$(UNAME_M)),arm64,amd64)
EXT :=
ifeq ($(UNAME_S),Darwin)
PLATFORM := macos
else
PLATFORM := linux
endif
endif

BUILD_DIR := client/.build/$(PLATFORM)
DIST_DIR := client/dist/$(PLATFORM)/$(ARCH)
CLIENT_BIN := $(BUILD_DIR)/printedge-client$(EXT)

.PHONY: build run package test server-build server-arm64 server-run server-check clean

build:
	cmake -S client -B $(BUILD_DIR) -G Ninja -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt;/opt/homebrew/opt/grpc;/opt/homebrew/opt/protobuf"
	cmake --build $(BUILD_DIR)
	@mkdir -p $(DIST_DIR)
	@cp $(CLIENT_BIN) $(DIST_DIR)/printedge-client$(EXT)

run: build
	@bash -c ' \
	  PID=""; \
	  cleanup() { trap - EXIT INT TERM; [ -n "$$PID" ] && kill -TERM "$$PID" 2>/dev/null || true; exit 0; }; \
	  trap cleanup EXIT INT TERM; \
	  hash_src() { find client/src server/proto -type f \( -name "*.cpp" -o -name "*.hpp" -o -name "*.proto" \) -exec stat -f "%m %N" {} + 2>/dev/null | sort | cksum; }; \
	  LAST=$$(hash_src); \
	  ./$(CLIENT_BIN) & PID=$$!; \
	  while true; do \
	    sleep 1; \
	    CUR=$$(hash_src); \
	    if [ "$$CUR" != "$$LAST" ]; then \
	      LAST="$$CUR"; \
	      echo "[PrintEdge] Code changed, rebuilding..."; \
	      if cmake --build $(BUILD_DIR) && cp $(CLIENT_BIN) $(DIST_DIR)/printedge-client$(EXT); then \
	        cleanup; \
	        ./$(CLIENT_BIN) & PID=$$!; \
	      fi; \
	    fi; \
	  done'

package: build server-build
	@mkdir -p $(DIST_DIR)
	@cp server/target/release/printedge-server$(EXT) $(DIST_DIR)/printedge-server$(EXT) 2>/dev/null || true

server-build:
	cd server && cargo build --release

server-arm64:
	cd server && cargo build --release --target aarch64-unknown-linux-gnu
	@mkdir -p server/dist/linux/arm64
	@cp server/target/aarch64-unknown-linux-gnu/release/printedge-server server/dist/linux/arm64/printedge-server

server-run:
	@command -v cargo-watch >/dev/null 2>&1 || cargo install cargo-watch --locked
	cd server && cargo watch -w src -w proto -x run

server-check:
	cd server && cargo check

test:
	cd server && cargo test

clean:
	@rm -rf client/.build client/dist server/dist
	cd server && cargo clean
