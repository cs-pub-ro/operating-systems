// SPDX-License-Identifier: BSD-3-Clause

/*
 * Ask for a password twice without showing what is typed, and say whether
 * the two match, the way passwd(1) does.
 *
 *     ./noecho
 *
 * What a terminal shows of what is typed is not up to the program that
 * reads it: the kernel's terminal driver echoes every character itself, as
 * it arrives.  Whether it does is one bit, ECHO, among the settings the
 * driver keeps for every terminal, and a program changes those settings with
 * ioctl(): TCGETS reads them into a struct termios, TCSETS writes them back.
 *
 * The settings belong to the terminal, not to the program, so they outlive
 * it: a program that ends with echo off leaves the shell that started it
 * with echo off.  This one turns echo back on however it ends, including
 * when it is ended by Ctrl-C.
 *
 * ioctl() with TCGETS and TCSETS is Linux; the portable way to the same two
 * calls is tcgetattr() and tcsetattr() from <termios.h>.  The structure the
 * kernel fills in is the one in <asm/termbits.h>, which is not the same as
 * the struct termios of <termios.h>, and the two headers cannot be used
 * together.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <asm/termbits.h>	/* the kernel's struct termios, and ECHO */

#define SECRET_LEN	128

/* The settings of the terminal before echo_off(); valid when `saved` is 1. */
static struct termios saved_settings;
static volatile sig_atomic_t saved;

/*
 * Turn echo off on the terminal open at `fd`, keeping its settings as they
 * were in `saved_settings`, for echo_restore().  Returns 0, or -1 with errno
 * set, to ENOTTY if `fd` is not a terminal.
 */
static int echo_off(int fd)
{
	/*
	 * TODO 1: read the settings of the terminal into `saved_settings`
	 * with ioctl() and TCGETS, and set `saved` once they are there.  Then
	 * write back a copy of them in which the ECHO bit of `c_lflag` is
	 * clear, with TCSETS.  Return -1 if either ioctl() fails; ioctl()
	 * has already set errno, to ENOTTY if `fd` is not a terminal.
	 */

	(void)fd;

	return 0;
}

/*
 * Put back the settings that echo_off() kept, if it kept any.  It is called
 * from a signal handler as well, and does nothing but a system call.
 */
static void echo_restore(int fd)
{
	/*
	 * TODO 2: if echo_off() kept the settings, write them back to the
	 * terminal with TCSETS, and remember that there is nothing kept any
	 * more.  Use nothing but the ioctl() here: this function is also
	 * called from a signal handler, where most library functions are not
	 * safe to call.
	 */

	(void)fd;
}

/*
 * A signal that ends the program, the SIGINT of Ctrl-C for one, would end it
 * with echo still off.  Put the settings back, then let the signal end the
 * program the way it would have, so that the shell sees the same exit
 * status.  Already written.
 */
static void on_signal(int sig)
{
	echo_restore(STDIN_FILENO);
	signal(sig, SIG_DFL);
	raise(sig);
}

/* Call on_signal() for the signals that end a program from the terminal. */
static void catch_signals(void)
{
	static const int signals[] = { SIGINT, SIGQUIT, SIGTERM, SIGHUP };
	struct sigaction sa;
	size_t i;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = on_signal;
	sigemptyset(&sa.sa_mask);

	for (i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
		sigaction(signals[i], &sa, NULL);
}

/*
 * Print `prompt` on standard error and read one line from `fd` into `buf`,
 * with echo off if `fd` is a terminal.  The line is cut at `size` - 1
 * characters, and the newline is not kept.  Returns the length of the line,
 * or -1 on error or if the input ends before a line does.
 */
static int read_secret(int fd, const char *prompt, char *buf, size_t size)
{
	size_t len = 0;
	int terminal = 1;
	ssize_t n;
	char c;

	fputs(prompt, stderr);

	if (echo_off(fd) < 0) {
		if (errno != ENOTTY) {
			perror("ioctl");
			echo_restore(fd);
			return -1;
		}
		terminal = 0;	/* not a terminal: there is no echo to stop */
	}

	/* One byte at a time, so that nothing after the newline is taken. */
	for (;;) {
		n = read(fd, &c, 1);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0 || c == '\n')
			break;
		if (len < size - 1)
			buf[len++] = c;
	}
	buf[len] = '\0';

	echo_restore(fd);

	/* The Enter that ended the line was not echoed either. */
	if (terminal)
		fputc('\n', stderr);

	if (n < 0) {
		perror("read");
		return -1;
	}
	if (n == 0 && len == 0)
		return -1;	/* the input ended */

	return len;
}

int main(void)
{
	char first[SECRET_LEN], second[SECRET_LEN];
	int ret;

	catch_signals();

	if (read_secret(STDIN_FILENO, "Password: ", first, sizeof(first)) < 0)
		return 1;
	if (read_secret(STDIN_FILENO, "Again: ", second, sizeof(second)) < 0)
		return 1;

	if (strcmp(first, second) == 0) {
		printf("The two passwords match, %zu character(s).\n", strlen(first));
		ret = 0;
	} else {
		printf("The two passwords do not match.\n");
		ret = 1;
	}

	/* A password should not stay in memory longer than it is needed. */
	memset(first, 0, sizeof(first));
	memset(second, 0, sizeof(second));

	return ret;
}
