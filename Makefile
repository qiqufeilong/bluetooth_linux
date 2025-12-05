TOPDIR = ./

CROSS = arm-linux-
CC= ${CROSS}gcc

EXTRA_LIBS += -lpthread
LDFLAGS += -W

EXEC =  ./bluetooth
OBJS =  main.o tty.o bluetooth.o 

all: $(EXEC)


$(EXEC): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS)  $(EXTRA_LIBS)

install:
	$(EXP_INSTALL) $(EXEC) $(INSTALL_DIR)

clean:
	-rm -f $(EXEC) *.elf *.elf2flt *.gdb *.o
