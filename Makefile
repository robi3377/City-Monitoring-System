CC     = gcc
CFLAGS = -Wall -Wextra -g

CM_SRCS  = main.c cli.c district.c utils.c permissions.c \
           operations.c filter.c logging.c symlinks.c
CM_OBJS  = $(CM_SRCS:.c=.o)

MON_SRCS = monitor_reports.c
MON_OBJS = $(MON_SRCS:.c=.o)

SCORER_SRCS = scorer.c
SCORER_OBJS = $(SCORER_SRCS:.c=.o)

HUB_SRCS = city_hub.c
HUB_OBJS = $(HUB_SRCS:.c=.o)

all: city_manager monitor_reports scorer city_hub

city_manager: $(CM_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

monitor_reports: $(MON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

scorer: $(SCORER_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

city_hub: $(HUB_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(CM_OBJS) $(MON_OBJS) $(SCORER_OBJS) $(HUB_OBJS) \
	      city_manager monitor_reports scorer city_hub
