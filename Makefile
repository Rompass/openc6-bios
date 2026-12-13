# ==============================================================================
# OpenC6 Automated Setup & Installer (Self-Bootstrapping)
# ==============================================================================
.PHONY: setup zc6_pack

setup:
	@if ! command -v gcc >/dev/null 2>&1; then \
		echo "[*] GCC compiler missing. Bootstrapping host build environment..."; \
		if [ -f /etc/arch-release ]; then \
			if [ "$$(id -u)" -eq 0 ]; then pacman -Sy --noconfirm gcc; else sudo pacman -Sy --noconfirm gcc; fi; \
		elif [ -f /etc/debian_version ]; then \
			if [ "$$(id -u)" -eq 0 ]; then apt-get update && apt-get install -y gcc; else sudo apt-get update && sudo apt-get install -y gcc; fi; \
		else \
			echo "[-] Unknown OS. Please install GCC manually."; exit 1; \
		fi; \
	fi
	@mkdir -p setup/build
	@gcc -std=c99 -Wall -Wextra -pedantic -D_POSIX_C_SOURCE=200809L \
		setup/main.c -o setup/build/openc6_installer
	@./setup/build/openc6_installer

zc6_pack:
	@cmake -S setup/zc6_pack -B setup/zc6_pack/build
	@cmake --build setup/zc6_pack/build
	@echo "[+] Built: setup/zc6_pack/build/zc6_pack"
