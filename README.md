# ft_irc

`ft_irc` is a custom IRC server implemented in C++98. Built using non-blocking I/O multiplexing via `poll()`, it enables real-time, multi-user text communication.

It adheres to RFC 1459 and RFC 2812 specifications, supporting user authentication, channel management, and message routing.

## Instructions

### How to compile
To compile the project, run `make` in the root directory.

### How to run the server
```zsh
./ircserv <port> <password>
```

### How to connect to the server
```zsh
irssi -c <ip_address> -p <port> -w <password> -n <nick>
```
