CC     = gcc
CFLAGS = -Wall -Wextra -g
TARGET = city_manager
SRCS   = main.c cli.c district.c utils.c permissions.c operations.c filter.c logging.c symlinks.c
OBJS   = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJS) $(TARGET)
