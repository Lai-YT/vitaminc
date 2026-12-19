EXEC := life
CC = ../../vitaminc

SRC := main.c life.c patterns.c
PSRC := $(SRC:.c=.i.c)

$(EXEC): $(PSRC)
	$(CC) $^ -o $@

%.i.c: %.c
	clang-18 -E -P -o $@ $<

clean:
	$(RM) *.i.c $(EXEC)
.PHONY: clean
