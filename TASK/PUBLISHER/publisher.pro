TEMPLATE = app
CONFIG += console c++11
CONFIG -= app_bundle
CONFIG -= qt

DDS_ROOT = $$(DDS_ROOT)
ACE_ROOT = $$(ACE_ROOT)
TAO_ROOT = $$(TAO_ROOT)

isEmpty(DDS_ROOT): error("DDS_ROOT not set - run setenv.cmd first")

IDL_SRC = $$PWD/../IDL
GEN_DIR = $$PWD/generated

INCLUDEPATH += $$DDS_ROOT $$ACE_ROOT $$TAO_ROOT $$TAO_ROOT/orbsvcs $$GEN_DIR $$PWD
LIBS += -L$$DDS_ROOT/lib -L$$ACE_ROOT/lib \
        -lOpenDDS_Dcps -lOpenDDS_Rtps -lOpenDDS_Rtps_Udp -lTAO_PortableServer -lTAO_AnyTypeCode -lTAO -lACE

# Step 1: opendds_idl processes the #pragma and generates TypeSupport code + IDL
opendds_idl.target = $$GEN_DIR/MessengerTypeSupportImpl.cpp
opendds_idl.commands = if not exist $$shell_path($$GEN_DIR) mkdir $$shell_path($$GEN_DIR) $$escape_expand(\\n\\t) \
    $$shell_path($$DDS_ROOT/bin/opendds_idl.exe) -o $$shell_path($$GEN_DIR) $$shell_path($$IDL_SRC/Messenger.idl)
opendds_idl.depends = $$IDL_SRC/Messenger.idl

# Step 2: tao_idl compiles the original Messenger.idl into stubs/skeletons
tao_idl_main.target = $$GEN_DIR/MessengerC.cpp
tao_idl_main.commands = $$shell_path($$ACE_ROOT/bin/tao_idl.exe) -I$$TAO_ROOT -I$$DDS_ROOT -o $$shell_path($$GEN_DIR) $$shell_path($$IDL_SRC/Messenger.idl)
tao_idl_main.depends = opendds_idl

# Step 3: tao_idl compiles the generated MessengerTypeSupport.idl
tao_idl_ts.target = $$GEN_DIR/MessengerTypeSupportC.cpp
tao_idl_ts.commands = $$shell_path($$ACE_ROOT/bin/tao_idl.exe) -I$$TAO_ROOT -I$$DDS_ROOT -I$$IDL_SRC -o $$shell_path($$GEN_DIR) $$shell_path($$GEN_DIR/MessengerTypeSupport.idl)
tao_idl_ts.depends = opendds_idl

QMAKE_EXTRA_TARGETS += opendds_idl tao_idl_main tao_idl_ts
PRE_TARGETDEPS += $$GEN_DIR/MessengerC.cpp $$GEN_DIR/MessengerTypeSupportC.cpp

SOURCES += main.cpp \
    $$GEN_DIR/MessengerC.cpp \
    $$GEN_DIR/MessengerS.cpp \
    $$GEN_DIR/MessengerTypeSupportImpl.cpp \
    $$GEN_DIR/MessengerTypeSupportC.cpp \
    $$GEN_DIR/MessengerTypeSupportS.cpp

HEADERS += \
    $$GEN_DIR/MessengerC.h \
    $$GEN_DIR/MessengerS.h \
    $$GEN_DIR/MessengerTypeSupportImpl.h \
    $$GEN_DIR/MessengerTypeSupportC.h \
    $$GEN_DIR/MessengerTypeSupportS.h

DESTDIR = $$PWD
TARGET = publisher