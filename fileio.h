#ifndef FILEIO_H
#define FILEIO_H

void chomp(char *line);
void cmd_import(const char *file);
void cmd_save(const char *file);
void cmd_load(const char *file);

#endif
