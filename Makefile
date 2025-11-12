.PHONY: all clean

#*****************************************************************************#
#                        RULES TO GENERATE TARGETS                            #
#*****************************************************************************#

# Define the Rules to build the core targets
all: CORE_TARGETS
	make -C ./bootloader -j
	make -C ./app -j

clean: CORE_TARGETS
	make -C ./bootloader clean
	make -C ./app clean

fr:all
	make -C ./app fr

flash:all
	make -C ./app flash


#*****************************************************************************#
#              GENERATE OBJECT FILE 
#*****************************************************************************#
CORE_TARGETS: $(OBJS)

