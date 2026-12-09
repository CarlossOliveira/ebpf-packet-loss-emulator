#ifndef REPORTING_H
#define REPORTING_H

#include "app_context.h"

/**
 * @brief Dumps the statistics for the currently loaded eBPF module to the console and a log file.
 *
 * @param ctx A pointer to the application context containing the BPF and interface information.
 * @return 0 on success, non-zero if nothing was reported or the log file could not be written.
 */
int dump_stats(const app_context_t *ctx);

#endif // !REPORTING_H
