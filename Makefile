SDKINC = SDK:Include/include_h

# C compiler flags: optimise and warn; use OS4 SDK includes
CFLAGS = -O2 -Wall -Wextra -I$(SDKINC)

# Link against auto-initialisation libs.  The raauto library is
# responsible for opening all ReAction class interfaces when
# using the reaction macros.
LDFLAGS = -lauto -lraauto

OBJS = main.o \
       controller/app.o \
       model/document.o \
       view/mainwin.o

AmiWriter: $(OBJS)
	gcc $(OBJS) -o AmiWriter $(LDFLAGS)

main.o: main.c controller/app.h
	gcc $(CFLAGS) -c main.c -o main.o

controller/app.o: controller/app.c controller/app.h model/document.h view/mainwin.h
	gcc $(CFLAGS) -c controller/app.c -o controller/app.o

model/document.o: model/document.c model/document.h
	gcc $(CFLAGS) -c model/document.c -o model/document.o

view/mainwin.o: view/mainwin.c view/mainwin.h model/document.h
	gcc $(CFLAGS) -c view/mainwin.c -o view/mainwin.o

clean:
	delete AmiWriter quiet
	delete $(OBJS) quiet