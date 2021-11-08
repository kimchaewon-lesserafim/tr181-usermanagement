include ../test_defines.mk

TARGET = $(OBJDIR)/run_common_test
$(info $(TARGET))
# SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o))) 

include ../test_targets.mk

