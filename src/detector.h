#ifndef DETECTOR_H
#define DETECTOR_H

typedef enum {
    THREAT_SAFE = 0,
    THREAT_WARNING = 1,
    THREAT_DANGEROUS = 2
} threat_level_t;

typedef struct {
    const char *pattern;
    const char *description;
    threat_level_t level;
} rule_t;

int detector_analyze(const char *query);

#endif /* DETECTOR_H */
