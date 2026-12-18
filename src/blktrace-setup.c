// SPDX-License-Identifier: GPL-3.0+
// Copyright (C) 2026 Western Digital Corporation or its affiliates.
//
// Issue BLKTRACESETUP (v1) or BLKTRACESETUP2 (v2) with the given setup flags
// on a block device, print the result as "0" or "-<errno>" and tear the trace
// down again.

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <linux/types.h>

/*
 * Private copies of the UAPI definitions, so that this builds against kernel
 * headers which do not have BLKTRACESETUP2 yet and does not clash with headers
 * which do.
 */
struct bt_user_trace_setup {
	char name[32];
	__u16 act_mask;
	__u32 buf_size;
	__u32 buf_nr;
	__u64 start_lba;
	__u64 end_lba;
	__u32 pid;
};

struct bt_user_trace_setup2 {
	char name[64];
	__u64 act_mask;
	__u32 buf_size;
	__u32 buf_nr;
	__u64 start_lba;
	__u64 end_lba;
	__u32 pid;
	__u32 flags;
	__u64 reserved[11];
};

#define BT_SETUP	_IOWR(0x12, 115, struct bt_user_trace_setup)
#define BT_TEARDOWN	_IO(0x12, 118)
#define BT_SETUP2	_IOWR(0x12, 142, struct bt_user_trace_setup2)

static void usage(const char *progname)
{
	fprintf(stderr, "usage: %s <device> v1|v2 [flags]\n", progname);
	exit(EXIT_FAILURE);
}

int main(int argc, char **argv)
{
	struct bt_user_trace_setup2 buts2;
	struct bt_user_trace_setup buts;
	unsigned long flags = 0;
	char *end;
	int fd, ret;

	if (argc < 3 || argc > 4)
		usage(argv[0]);

	if (argc == 4) {
		errno = 0;
		flags = strtoul(argv[3], &end, 0);
		if (errno || *end || flags > 0xffffffffUL)
			usage(argv[0]);
	}

	fd = open(argv[1], O_RDONLY);
	if (fd < 0) {
		perror("open");
		return EXIT_FAILURE;
	}

	if (strcmp(argv[2], "v1") == 0) {
		if (flags)
			usage(argv[0]);
		memset(&buts, 0, sizeof(buts));
		buts.buf_size = 4096;
		buts.buf_nr = 2;
		ret = ioctl(fd, BT_SETUP, &buts);
	} else if (strcmp(argv[2], "v2") == 0) {
		memset(&buts2, 0, sizeof(buts2));
		buts2.buf_size = 4096;
		buts2.buf_nr = 2;
		buts2.flags = flags;
		ret = ioctl(fd, BT_SETUP2, &buts2);
	} else {
		usage(argv[0]);
	}

	if (ret < 0) {
		printf("%d\n", -errno);
	} else {
		printf("0\n");
		if (ioctl(fd, BT_TEARDOWN) < 0) {
			perror("BLKTRACETEARDOWN");
			close(fd);
			return EXIT_FAILURE;
		}
	}

	close(fd);
	return EXIT_SUCCESS;
}
