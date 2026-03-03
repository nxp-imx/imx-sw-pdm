LibraryRoot := $(shell pwd)

ModuleName := $(notdir $(LibraryRoot))

LibraryDirectory  :=  libraries

SourceDirectory      := $(LibraryRoot)/source
ObjectDirectory      := $(LibraryRoot)/object
DependDirectory      :=  $(LibraryRoot)/depend

#GccInclude = /usr/aarch64-linux-gnu/aarch64-linux-gnu/include/c++/7.4.0/ /usr/aarch64-linux-gnu/aarch64-linux-gnu/include/c++/7.4.0/aarch64-linux-gnu

#GccVersion = $(shell expr `$(CC) -dumpversion | cut -f1`)
#GccInclude = $(SDKTARGETSYSROOT)/usr/include/c++/$(GccVersion) $(SDKTARGETSYSROOT)/usr/include/c++/$(GccVersion)/aarch64-poky-linux
GccInclude = $(SDKTARGETSYSROOT)/usr/include/

IncludeDirectories     := $(LibraryRoot)/include  $(GccInclude)
IncludePaths := $(addprefix -I, $(IncludeDirectories))

CC := $(CLANGCC)
CPP := $(CLANGCXX)
AR ?=  ar
RM ?= rm -f
LD ?=  ld
DEP:= $(CLANGCXX)
RELEASE_DIR = ../release

CrossCompileSettings = -march=armv8-a -target aarch64-linux-gnu -Wno-unused-command-line-argument
NativeCompileSettings := -march=armv8-a -Wno-unused-command-line-argument
X86CompileSettings := -Wno-unused-command-line-argument

export DepAndCCCommonFlags :=  -DUSE_ARM_INLINE $(CrossCompileSettings)
DEPENDENCY := $(DepAndCCCommonFlags) -MM -MT

ArFlags ?= -rUc
DllFlags ?= -DLINUX -fPIC
CppFlags := -c $(DepAndCCCommonFlags) -O3 -std=c++17 -fno-rtti $(DllFlags)
CFlags :=   -c $(DepAndCCCommonFlags) -O3 -std=c99 $(DllFlags)

module.mkDep += $(LibraryRoot)/module.mk

ModuleCppSourceFilesWithPath := $(wildcard source/*.cpp)
ModuleCppSourceFiles := $(patsubst source/%.cpp,%.cpp,$(ModuleCppSourceFilesWithPath))
ModuleCppObjectFiles := $(patsubst %.cpp,$(ObjectDirectory)/%.o,$(ModuleCppSourceFiles))
ModuleCppDependFiles := $(patsubst %.cpp,$(DependDirectory)/%.dep,$(ModuleCppSourceFiles))
ModuleCppLIBSOFiles := $(patsubst %.cpp,$(LibraryDirectory)/lib%.so,$(ModuleCppSourceFiles))


.SECONDARY: $(ModuleCppDependFiles) $(ModuleCDependFiles) $(ModuleCppObjectFiles) $(ModuleCObjectFiles) lib$(ModuleName).so

.PRECIOUS : %.o %.dep %.a %.so

LIBRARY = libimxswpdm.so
VERSION = 1
SONAME = $(LIBRARY).$(VERSION)

default  : ObjectDirectories $(LibraryDirectory)/lib$(ModuleName).so $(LIBRARY)
#shared   : ObjectDirectories $(LibraryDirectory)/lib$(ModuleName).so
#default: $(ModuleCppDependFiles) $(ModuleCDependFiles) $(ModuleCppObjectFiles) $(ModuleCObjectFiles) lib$(ModuleName).so


$(ObjectDirectory)/%.o : $(SourceDirectory)/%.cpp $(DependDirectory)/%.dep  module.mk $(module.mkDep) | ObjectDirectories
	$(CPP) $(CppFlags)  $< $(IncludePaths) -o $@


$(DependDirectory)/%.dep : $(SourceDirectory)/%.cpp module.mk $(module.mkDep)  module.mk $(module.mkDep) | ObjectDirectories
	$(DEP) $< $(IncludePaths) $(DEPENDENCY)  $(DependDirectory)/$(*F).dep > $(DependDirectory)/$(*F).dep

$(LibraryDirectory)/lib%.so : $(ObjectDirectory)/%.o $(DependDirectory)/%.dep  module.mk $(module.mkDep) | ObjectDirectories
	$(CC)  $(dllFlags)$(@F)  -o $@   $<

$(LibraryDirectory)/lib$(ModuleName).a:  $(ModuleCppObjectFiles)  module.mk $(module.mkDep) | ObjectDirectories
	$(AR) $(ArFlags)  $@ $(ModuleCppObjectFiles) $(ModuleCcObjectFiles)

$(LibraryDirectory)/lib$(ModuleName).so: $(ModuleCppObjectFiles) module.mk $(module.mkDep) | ObjectDirectories

$(LIBRARY): $(ModuleCppObjectFiles)
	$(CXX) $(DllFlags) $(ModuleCppObjectFiles) -shared -o $(LibraryDirectory)/$(LIBRARY).$(VERSION) -Wl,-soname,$(SONAME)
	$(STRIP) --strip-all $(LibraryDirectory)/$(LIBRARY).$(VERSION)
	cp $(LibraryDirectory)/$(LIBRARY).$(VERSION) $(RELEASE_DIR)

ObjectDirectories:
	@mkdir -p $(ObjectDirectory)
	@mkdir -p $(DependDirectory)
	@mkdir -p $(LibraryDirectory)

clean:
	rm -rf depend*
	rm -rf object*
	rm -rf $(LibraryDirectory)
