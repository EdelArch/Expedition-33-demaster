TARGET   = co33
OBJS     = main.o

CFLAGS   = -O2 -G0 -Wall -std=gnu99 -Wno-misleading-indentation -Wno-unused-variable
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS  = $(CFLAGS)

LIBS     = -lpspgu -lpspaudio -lpsppower -lm

EXTRA_TARGETS   = EBOOT.PBP
PSP_EBOOT_TITLE = Clair Obscur 33 Max

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak