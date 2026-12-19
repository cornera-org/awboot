#include "bootconf.h"
#include "loaders.h"

#if CONFIG_BOOT_SDCARD || CONFIG_BOOT_MMC

static char boot_cfg_buffer[512];

// Copy value without line ending chars or leading spaces
// Copies the value of a "name = value" line: at most maxlen characters, and
// a terminator only when there is room left for it. Callers that want a
// string pass the buffer size minus one on a zeroed buffer.
static void val_copy(char *dst, const char *src, uint32_t maxlen)
{
	// Trim var name
	while (*src != '=') {
		if (*src == '\0' || *src == '\r' || *src == '\n') {
			return;
		}
		src++;
	}
	// Move right after the =
	src++;
	// Trim more spaces
	while (*src == ' ' || *src == '\t') {
		src++;
	}

	while (maxlen > 0U) {
		if (*src == '\0' || *src == '\r' || *src == '\n') {
			break;
		}
		*dst++ = *src++;
		maxlen--;
	}
	if (maxlen > 0U)
		*dst = '\0';
}

/*
  Read boot config file, get active slot config
*/
char bootconf_get_slot(const char *filename)
{
	int	  bytes_read;
	char *line_start;
	char  name = '?';

	bytes_read = read_file(filename, (BYTE *)boot_cfg_buffer);
	// The file is not a string: end it, so a shorter file than the last
	// one read does not expose the old tail.
	if (bytes_read >= 0 && (size_t)bytes_read < sizeof(boot_cfg_buffer)) {
		boot_cfg_buffer[bytes_read] = '\0';
	}

	if (bytes_read <= 0) {
		error("BOOT: Missing or empty %s file\r\n", filename);
		return 'R';
	}

	line_start = boot_cfg_buffer;

	while (line_start != NULL && *line_start != '\0' && (line_start - boot_cfg_buffer) <= bytes_read) {
		while (*line_start == ' ')
			line_start++;

		// Commented or empty lines
		if (*line_start == '#' || *line_start == '\n') {
			line_start = strchr(line_start, '\n');
			if (line_start)
				line_start++;
			continue;
		}

		if (strncmp(line_start, "slot", sizeof("slot") - 1) == 0) {
			val_copy(&name, line_start, 1);
			break;
		}
		line_start = strchr(line_start, '\n');
		if (line_start)
			line_start++;
	}
	// Slot name not found, use recovery
	if (name == '?') {
		error("BOOT: slot not found\r\n");
		name = 'R';
	}

	return name;
}

/*
  Read boot config file, get master app slot (M|N)
  Defaults to 'M' if missing or unknown
*/
char bootconf_get_master_slot(const char *filename)
{
	int	  bytes_read;
	char *line_start;
	char  name = 'M';

	bytes_read = read_file(filename, (BYTE *)boot_cfg_buffer);
	// The file is not a string: end it, so a shorter file than the last
	// one read does not expose the old tail.
	if (bytes_read >= 0 && (size_t)bytes_read < sizeof(boot_cfg_buffer)) {
		boot_cfg_buffer[bytes_read] = '\0';
	}

	if (bytes_read <= 0) {
		error("BOOT: Missing or empty %s file\r\n", filename);
		return 'M';
	}

	line_start = boot_cfg_buffer;

	while (line_start != NULL && *line_start != '\0' && (line_start - boot_cfg_buffer) <= bytes_read) {
		while (*line_start == ' ')
			line_start++;

		// Commented or empty lines
		if (*line_start == '#' || *line_start == '\n') {
			line_start = strchr(line_start, '\n');
			if (line_start)
				line_start++;
			continue;
		}

		if (strncmp(line_start, "master", sizeof("master") - 1) == 0) {
			val_copy(&name, line_start, 1);
			break;
		}
		line_start = strchr(line_start, '\n');
		if (line_start)
			line_start++;
	}
	// Unknown master, use M
	if (name != 'M' && name != 'N') {
		error("BOOT: invalid master slot\r\n");
		name = 'M';
	}

	return name;
}

/*
  Read state file to know if slot is marked bad
  Return true (slot good) is missing/empty
*/bool bootconf_is_slot_state_good(const char *filename)
{
	int	  bytes_read;
	char *line_start;

	bytes_read = read_file(filename, (BYTE *)boot_cfg_buffer);
	// The file is not a string: end it, so a shorter file than the last
	// one read does not expose the old tail.
	if (bytes_read >= 0 && (size_t)bytes_read < sizeof(boot_cfg_buffer)) {
		boot_cfg_buffer[bytes_read] = '\0';
	}

	if (bytes_read <= 0) {
		error("BOOT: Missing or empty %s file\r\n", filename);
		return true;
	}

	line_start = boot_cfg_buffer;

	while (line_start != NULL && *line_start != '\0' && (line_start - boot_cfg_buffer) <= bytes_read) {
		while (*line_start == ' ')
			line_start++;

		// Commented or empty lines
		if (*line_start == '#' || *line_start == '\n') {
			line_start = strchr(line_start, '\n');
			if (line_start)
				line_start++;
			continue;
		}

		if (strncmp(line_start, "bad", sizeof("bad") - 1) == 0) {
			return false;
		} else if (strncmp(line_start, "good", sizeof("good") - 1) == 0) {
			return true;
		}
		line_start = strchr(line_start, '\n');
		if (line_start)
			line_start++;
	}

	return true;
}

uint8_t bootconf_load_slot_data(const char *filename, slot_t *slot)
{
	int	  bytes_read;
	char *line_start;

	memset(slot, 0, sizeof(slot_t));

	bytes_read = read_file(filename, (BYTE *)boot_cfg_buffer);
	// The file is not a string: end it, so a shorter file than the last
	// one read does not expose the old tail.
	if (bytes_read >= 0 && (size_t)bytes_read < sizeof(boot_cfg_buffer)) {
		boot_cfg_buffer[bytes_read] = '\0';
	}

	if (bytes_read <= 0) {
		return 1;
	}

	line_start = boot_cfg_buffer;

	while (line_start != NULL && *line_start != '\0' && (line_start - boot_cfg_buffer) <= bytes_read) {
		while (*line_start == ' ')
			line_start++;

		// Commented or empty lines
		if (*line_start == '#' || *line_start == '\n') {
			line_start = strchr(line_start, '\n');
			if (line_start)
				line_start++;
			continue;
		}

		if (strncmp(line_start, "kernel", sizeof("kernel") - 1) == 0) {
			val_copy(slot->kernel_filename, line_start, MAX_FILENAME_SIZE - 1);
		} else if (strncmp(line_start, "dtb", sizeof("dtb") - 1) == 0) {
			val_copy(slot->dtb_filename, line_start, MAX_FILENAME_SIZE - 1);
		} else if (strncmp(line_start, "initrd", sizeof("initrd") - 1) == 0) {
			val_copy(slot->initrd_filename, line_start, MAX_FILENAME_SIZE - 1);
		} else if (strncmp(line_start, "args", sizeof("args") - 1) == 0) {
			val_copy(slot->kernel_cmd, line_start, MAX_CMD_SIZE - 1);
		}

		line_start = strchr(line_start, '\n');
		if (line_start)
			line_start++;
	}

	return 0;
}

#endif /* CONFIG_BOOT_SDCARD || CONFIG_BOOT_MMC */