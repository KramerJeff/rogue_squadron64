# pi_dma_worker

## Port from build-check

Source: fork MikeSemicolonD/rogue_squadron64, branch build-check (b470215). File ends in OBJECT MATCH.

- Matched: piDmaWorker (75), submitDmaRequestBatch (109).
- Local types: `struct PiDmaRingEntry` (0x14, ring `D_main_801112B0[256]`), `struct PiDmaBatchRequest` (0xC). Added `#include "main/service_workers.h"`.
- `D_main_bss_801126B8` stays `volatile` everywhere. Their non-volatile symbol alias for it was not needed.
- `submitDmaRequestBatch` needs a `static inline` copy of `dispatchPendingPiDmaToWorker` (`dispatchPendingPiDmaInline`):
  the out-of-line function comes later in the file, so gcc cannot inline it. Its `msg[0x18]` buffer is passed
  uninitialised to `sendServiceMessage`, as in the already-matched out-of-line function.
