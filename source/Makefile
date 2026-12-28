# KITSUNE for the KSUN UV60D. Called by ../build.sh, which gives the version: make VERSION=2.19
T      = ../tools
TARGET = --target=thumbv6m-none-eabi -mcpu=cortex-m0 -mfloat-abi=soft -ffreestanding -Oz -fomit-frame-pointer
CFLAGS = $(TARGET) -std=c2x -fshort-enums -flto=full -ffunction-sections -fdata-sections -MMD -Wno-everything \
	-DVERSION_STRING=\"v$(VERSION)\" -isystem $(T)/include -I. \
	-Iexternal/CMSIS_5/CMSIS/Core/Include -Iexternal/CMSIS_5/Device/ARM/ARMCM0/Include
LFLAGS = $(TARGET) -nostdlib -fuse-ld=lld -flto=full -Wl,--lto-O2,--lto-CGO2 -Wl,-Map=fw.map -Wl,-T,firmware.ld -Wl,--gc-sections

# the order decides where things are in the file
OBJS = start.o init.o external/printf/printf.o \
	$(addprefix driver/, adc.o backlight.o bk1080.o bk4819.o crc.o eeprom.o gpio.o i2c.o keyboard.o spi.o st7565.o system.o systick.o uart.o) \
	$(addprefix app/, action.o app.o chFrScanner.o common.o dtmf.o flashlight.o fm.o generic.o main.o menu.o spectrum.o scanner.o uart.o) \
	am_fix.o audio.o bitmaps.o board.o dcs.o font.o frequencies.o functions.o helper/battery.o helper/boot.o misc.o radio.o scheduler.o settings.o \
	$(addprefix ui/, battery.o fmradio.o helper.o inputbox.o main.o menu.o scanner.o status.o ui.o welcome.o) version.o main.o

kitsune: $(OBJS) $(T)/mini.o
	clang $(LFLAGS) $^ -o $@

$(T)/mini.o: $(T)/mini.c
	clang $(TARGET) -isystem $(T)/include -ffunction-sections -c $< -o $@

%.o: %.c
	clang $(CFLAGS) -c $< -o $@

%.o: %.S
	clang $(TARGET) -c $< -o $@

clean:
	rm -f kitsune fw.map $(OBJS) $(OBJS:.o=.d) $(T)/mini.o

-include $(OBJS:.o=.d)
