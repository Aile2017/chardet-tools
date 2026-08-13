###############################################################################
# chardet-tools: MSVC (x64) build
#   nmake -f vcc.mak          -- build all tools
#   nmake -f vcc.mak clean    -- remove build artifacts
###############################################################################

NAME       = vcc
OBJ_SUFFIX = obj
INTDIR     = obj\$(NAME)

TARGETS = \
 release\uchardet-cli.exe \
 release\chardet-cli.exe  \
 release\ced-cli.exe

all: PRE $(TARGETS)

PRE:
	-@if not exist release   mkdir release
	-@if not exist obj       mkdir obj
	-@if not exist $(INTDIR) mkdir $(INTDIR)

DEF  = /D NDEBUG /D _CRT_SECURE_NO_WARNINGS
COPT = /nologo $(DEF) /utf-8 /O1 /GR- /W3 /wd4267 /MD /c
LOPT = /nologo /manifest:no /OPT:REF

LIBS = kernel32.lib user32.lib

release\uchardet-cli.exe: PRE $(INTDIR)\uchardet-cli.$(OBJ_SUFFIX)
	link $(LOPT) /OUT:$@ $(INTDIR)\uchardet-cli.$(OBJ_SUFFIX) $(LIBS)

release\chardet-cli.exe: PRE $(INTDIR)\chardet-cli.$(OBJ_SUFFIX)
	link $(LOPT) /OUT:$@ $(INTDIR)\chardet-cli.$(OBJ_SUFFIX) $(LIBS)

release\ced-cli.exe: PRE $(INTDIR)\ced-cli.$(OBJ_SUFFIX)
	link $(LOPT) /OUT:$@ $(INTDIR)\ced-cli.$(OBJ_SUFFIX) $(LIBS)

{.}.c{$(INTDIR)}.obj:
	cl $(COPT) /Fo$@ $**

clean:
	-del /Q $(INTDIR)\*.$(OBJ_SUFFIX)
	-del /Q release\uchardet-cli.exe release\chardet-cli.exe release\ced-cli.exe
	-rmdir $(INTDIR)
	-rmdir obj
