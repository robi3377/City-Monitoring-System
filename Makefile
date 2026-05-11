CC      = gcc
CFLAGS  = -Wall -Wextra -g

# city_manager sources
CM_SRCS = main.c cli.c district.c utils.c permissions.c \
          operations.c filter.c logging.c symlinks.c
CM_OBJS = $(CM_SRCS:.c=.o)

# monitor_reports sources
MR_SRCS = monitor_reports.c
MR_OBJS = $(MR_SRCS:.c=.o)

ALL_OBJS = $(CM_OBJS) $(MR_OBJS)

.PHONY: all clean

all: city_manager monitor_reports

city_manager: $(CM_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

monitor_reports: $(MR_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(ALL_OBJS) city_manager monitor_reports
