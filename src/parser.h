#ifndef PARSER_H
#define PARSER_H

int split_fields(char *line, char *f[], int limite);
int parse_id(const char *campo, long *id);
int parse_fecha(const char *campo);
int parse_hour(const char *campo, double *val, int *pres);

#endif
