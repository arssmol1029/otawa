BENCHS=../../../otest/benchs/arm-so
TARGET='$(BENCHS)/$(EXEC)/$(EXEC).elf'
LOG=-v

COMMON = \
	--add-prop otawa::CACHE_CONFIG_PATH=cache.xml \
	require:otawa::icat::EVENTS_FEATURE \
	require:otawa::trivial::EVENT_ADDING_FEATURE
WCET = \
	require:otawa::ipet::WCET_FEATURE


all:
	@echo "Run with 'make test EXEC=EXEC.elf'"

test:
	operform $(LOG) $(TARGET) $(COMMON)

wcet:
	operform $(LOG) $(TARGET) $(COMMON) $(WCET)

memcheck:
	valgrind operform $(LOG) $(TARGET) $(COMMON)
