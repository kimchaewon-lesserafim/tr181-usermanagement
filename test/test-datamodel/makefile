INCDIR = $(realpath ../mock_includes)
MOCK_SRCDIR = $(realpath ../mock_src)

include ../test_defines.mk

LDFLAGS +=  -lamxb \
			-Wl,--wrap=sysconf_check_userdata_new,--wrap=sysconf_check_userdata_edit,--wrap=sysconf_check_userdata_del \
			-Wl,--wrap=sysconf_check_groupdata_new,--wrap=sysconf_check_groupdata_edit,--wrap=sysconf_check_groupdata_del \
			-Wl,--wrap=sysconf_add_user,--wrap=sysconf_edit_user,--wrap=sysconf_del_user \
			-Wl,--wrap=sysconf_add_group,--wrap=sysconf_edit_group,--wrap=sysconf_del_group \
			-Wl,--wrap=is_password_storage_hashed -Wl,--wrap=crypt \
			-Wl,--wrap=usermanagement_get_dm

TARGET = $(OBJDIR)/test-datamodel
$(info $(TARGET))
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

include ../test_targets.mk
