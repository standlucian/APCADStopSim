BINDIR = $(ROOT)/usr/bin
MAN1DIR = $(ROOT)/usr/share/man/man1

FC = gfortran
FFLAGS = -w

SRC = dweiko.for
DIM = dweiko.dim
OBJ = dweiko.o
EXE = dweiko
MAN = dweiko.1

$(EXE): $(OBJ)
	$(FC) $(LDFLAGS) -o $@ $<

all: $(EXE)

%.o : %.for $(DIM)
	$(FC) $(FFLAGS) -c $<

clean:
	rm -f $(OBJ) $(EXE) *~

install: $(EXE)
	install -m 755 -d $(BINDIR)
	install -m 755 -d $(MAN1DIR)
	install -m 755 $(EXE) $(BINDIR)
	install -m 644 $(MAN) $(MAN1DIR)
