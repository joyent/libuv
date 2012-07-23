ACLOCAL_AMFLAGS = -I m4
EXTRA_DIST = src m4 test LICENSE README.md AUTHORS
SUBDIRS = src/unix src/win test .

test: all
	@test/runtest$(E)

bench: all
	@test/runbenchmark$(E)
