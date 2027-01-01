PORTNAME=	syck
DISTVERSION=	0.72
CATEGORIES=	textproc devel
MASTER_SITES=	https://github.com/rurban/syck/releases/download/${DISTVERSION}/

MAINTAINER=	reini.urban@gmail.com
COMMENT=	YAML 1.0, 1.1 and 1.2 parser and emitter library
WWW=		https://github.com/rurban/syck

LICENSE=	MIT
LICENSE_FILE=	${WRKSRC}/COPYING

USES=		bison libtool
USE_LDCONFIG=	yes

GNU_CONFIGURE=	yes
CONFIGURE_ARGS=	--disable-static \
		--disable-werror

INSTALL_TARGET=	install-strip
TEST_TARGET=	check

PLIST_FILES=	include/syck.h \
		include/syck_st.h \
		lib/libsyck.so \
		lib/libsyck.so.1 \
		lib/libsyck.so.1.0.0

post-install:
	${RM} -r ${STAGEDIR}${DOCSDIR}

.include <bsd.port.mk>
