NAME		= ft_ping

CC			= gcc
CFLAGS		= -Wall -Wextra -Werror
LDLIBS		= -lm

SRCS		= main.c network.c parser.c

HEADERS		= ft_ping.h network.h parser.h

OBJS		= $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME) -lm

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean
	$(MAKE) all

.PHONY: all clean fclean re
