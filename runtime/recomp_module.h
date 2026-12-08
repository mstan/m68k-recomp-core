/* Records emitted by the function-level emitters' module mode
 * (profiles/genesis codegen_set_module). One RecompModule per program image
 * loaded at a fixed address. The consumer validates a body against the live
 * bytes (extent + FNV-1a 64) before running it, and owns RecompModuleState.
 * The consumer's recomp_module_runtime.h defines GEN_MODULE_ENTER,
 * GEN_MODULE_STEP, GEN_MODULE_EXCEPTION, GEN_MODULE_RTE, GEN_MODULE_RESUME,
 * GEN_MODULE_STOP, GEN_MODULE_RTS, GEN_MODULE_RETURNED and
 * GEN_MODULE_CONTINUE; see code_generator.h. */
#ifndef RECOMP_MODULE_H
#define RECOMP_MODULE_H
#include <stdint.h>

typedef void (*RecompModuleBodyFn)(uint32_t entry);
typedef struct {
    uint32_t owner, begin, end;  /* canonical entry; guarded bytes [begin,end) */
    uint64_t hash;               /* FNV-1a 64 of the guarded bytes */
} RecompModuleBody;
typedef struct {
    uint64_t epoch;              /* consumer: code epoch the body was proven at */
    uint64_t rejected;           /* consumer: code epoch the proof last failed at */
} RecompModuleState;
typedef struct {
    uint32_t pc;                 /* instruction start */
    RecompModuleBodyFn body;     /* the one body that owns it */
    int index;                   /* into bodies/state */
} RecompModuleResume;
typedef struct {
    const char *name;
    uint32_t base, size;
    const RecompModuleBody *bodies;
    RecompModuleState *state;
    unsigned body_count;
    const RecompModuleResume *resume;   /* sorted by pc */
    unsigned resume_count;
} RecompModule;

#include "recomp_module_runtime.h"
#endif
