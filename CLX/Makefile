# make for clx
FFLAGS=
FC=fort77
ALLOBJ=newpage.o ffctrls.o cleb.o djmm.o q.o threej.o

clx: clx.o ampder_50.o $(ALLOBJ)
	$(FC) $(FFLAGS) -o clx clx.o ampder_50.o $(ALLOBJ)

clx.o: clx.f
	$(FC) -c $(FFLAGS) clx.f

ampder_50.o: ampder_50.f
	$(FC) -c $(FFLAGS) ampder_50.f

ampder.o: ampder.f
	$(FC) -c $(FFLAGS) ampder.f

newpage.o: newpage.f
	$(FC) -c $(FFLAGS) newpage.f

djmm.o: djmm.f
	$(FC) -c $(FFLAGS) djmm.f

ffctrls.o: ffctrls.f
	$(FC) -c $(FFLAGS) ffctrls.f 

q.o: q.f
	$(FC) -c $(FFLAGS) q.f

threej.o: threej.f
	$(FC) -c $(FFLAGS) threej.f

cleb.o: cleb.f
	$(FC) -c $(FFLAGS) cleb.f



