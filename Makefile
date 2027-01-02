CC =			cc
CFLAGS =		-Wall -Wextra -Wpedantic
CFLAGS_RELEASE =	${CFLAGS} -O2 -DNDEBUG
CFLAGS_DEBUG =		${CFLAGS} -g
CFLAGS_DEV =		${CFLAGS}
CFLAGS_PREPROC = 	${CFLAGS} -E
INCS =			-I/usr/local/include
LIBS =			-L/usr/local/lib -lX11 -lXrender -lm
PREFIX =		/usr/local
BINDIR =		bin
BIN_MODE =		0755
STRIP =		strip
SRC =			xzm.c util.c
CONFIG_DEF = 		config.def.h
CONFIG=		config.h
HEADERS =		${CONFIG} xzm.h util.h
SRC_ALL =		${SRC} ${HEADERS}
BIN =			xzm

all: dev

dev: ${SRC_ALL}
	${CC} ${CFLAGS_DEV} -o ${BIN} ${INCS} ${LIBS} ${SRC}

debug: ${SRC_ALL}
	${CC} ${CFLAGS_DEBUG} -o ${BIN} ${INCS} ${LIBS} ${SRC}

preproc: ${SRC_ALL}
	${CC} ${CFLAGS_PREPROC} ${INCS} ${SRC}

release: ${SRC_ALL}
	${CC} ${CFLAGS_RELEASE} -o ${BIN} ${INCS} ${LIBS} ${SRC}

install: release
	mkdir -p ${PREFIX}/${BINDIR}
	cp ${BIN} ${PREFIX}/${BINDIR}
	@chmod ${BIN_MODE} ${PREFIX}/${BINDIR}/${BIN}
	${STRIP} ${PREFIX}/${BINDIR}/${BIN}

${CONFIG}:
	cp ${CONFIG_DEF} ${.TARGET}

.PHONY: clean
clean:
	rm -f ${BIN}
