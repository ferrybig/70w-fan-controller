.PHONY: setup build upload clean monitor all

# Detect Python command
PYTHON := $(shell command -v python3 2> /dev/null || command -v python)
VENV_DIR := .venv
VENV_BIN := $(VENV_DIR)/bin
PIO := $(VENV_BIN)/pio

# Default target
all: build

# Setup virtual environment and install PlatformIO
setup:
	@echo "Setting up Python virtual environment..."
	@test -d $(VENV_DIR) || $(PYTHON) -m venv $(VENV_DIR)
	@echo "Installing/upgrading PlatformIO..."
	@$(VENV_BIN)/pip install --upgrade platformio
	@echo "Setup complete! Virtual environment ready at $(VENV_DIR)"

# Ensure venv exists before running PlatformIO commands
$(PIO):
	@echo "Virtual environment not found. Running setup..."
	@$(MAKE) setup

# Build the project
build: $(PIO)
	@echo "Building project..."
	@$(PIO) run

# Upload to device
upload: $(PIO)
	@echo "Uploading firmware..."
	@$(PIO) run --target upload

# Open serial monitor
monitor: $(PIO)
	@echo "Opening serial monitor..."
	@$(PIO) device monitor

# Clean build files
clean: $(PIO)
	@echo "Cleaning build files..."
	@$(PIO) run --target clean
