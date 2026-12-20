#include <sys/mman.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "librecomp/rsp.hpp"

uint8_t dmem[0x1000];
uint16_t rspReciprocals[512];
uint16_t rspInverseSquareRoots[512];

static std::vector<std::pair<uint32_t, uint32_t>> dma_writes;

static void replay_dma_write(uint8_t *rdram, uint32_t mem, uint32_t dram, uint32_t len) {
    dma_dmem_to_rdram(rdram, mem, dram, len);
    dma_writes.emplace_back(dram & 0xFFFFF8, len + 1);
}

#undef DO_DMA_WRITE
#define DO_DMA_WRITE(wr_len) replay_dma_write(rdram, dma_mem_address, dma_dram_address, (wr_len))

#include "aspMain.cpp"

static const uint8_t ucode_data[] = {
#include "aspMain_data.inc"
};

static const size_t RDRAM_SIZE = 0x1000000;
static const uint32_t DMA_MASK = 0xFFFFFF;

static void init_tables() {
    rspReciprocals[0] = 0xFFFF;
    for (uint32_t i = 1; i < 512; i++) {
        uint64_t b = (uint64_t(1) << 34) / (i + 512);
        rspReciprocals[i] = uint16_t((b + 1) >> 8);
    }
    for (uint32_t i = 0; i < 512; i++) {
        uint64_t a = (i + 512) >> ((i & 1) ? 1 : 0);
        uint64_t b = uint64_t(1) << 17;
        while (a * (b + 1) * (b + 1) < (uint64_t(1) << 44)) {
            b++;
        }
        rspInverseSquareRoots[i] = uint16_t(b >> 1);
    }
}

static uint32_t be32(const uint8_t *p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

static void put_be32(FILE *f, uint32_t v) {
    uint8_t b[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)};
    fwrite(b, 1, 4, f);
}

static std::vector<uint8_t> read_file(const char *path) {
    std::vector<uint8_t> bytes;
    FILE *f = fopen(path, "rb");
    if (f == nullptr) {
        return bytes;
    }
    uint8_t buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        bytes.insert(bytes.end(), buf, buf + n);
    }
    fclose(f);
    return bytes;
}

static const char *exit_name(RspExitReason r) {
    switch (r) {
    case RspExitReason::Broke:
        return "Broke";
    case RspExitReason::ImemOverrun:
        return "ImemOverrun";
    case RspExitReason::UnhandledJumpTarget:
        return "UnhandledJumpTarget";
    default:
        return "Other";
    }
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: replay <capture> <out>\n");
        return 2;
    }
    std::vector<uint8_t> cap = read_file(argv[1]);
    if (cap.size() < 76 || memcmp(cap.data(), "RS64AUD1", 8) != 0) {
        fprintf(stderr, "replay: %s is not an RS64AUD1 capture\n", argv[1]);
        return 2;
    }
    uint8_t *rdram = static_cast<uint8_t *>(
        mmap(nullptr, RDRAM_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0));
    if (rdram == MAP_FAILED) {
        fprintf(stderr, "replay: no memory for RDRAM\n");
        return 2;
    }
    uint32_t task[16];
    for (int i = 0; i < 16; i++) {
        task[i] = be32(&cap[8 + i * 4]);
    }
    uint32_t count = be32(&cap[72]);
    uint32_t high = 0;
    bool have_high = false;
    size_t at = 76;
    for (uint32_t r = 0; r < count; r++) {
        if (at + 8 > cap.size()) {
            fprintf(stderr, "replay: capture is cut short\n");
            return 2;
        }
        uint32_t addr = be32(&cap[at]);
        uint32_t size = be32(&cap[at + 4]);
        if (!have_high) {
            high = addr & ~DMA_MASK;
            have_high = true;
        }
        if ((addr & ~DMA_MASK) != high) {
            fprintf(stderr, "replay: region %08X is outside the %08X window\n", addr, high);
            return 2;
        }
        addr &= DMA_MASK;
        if (at + 8 + size > cap.size() || uint64_t(addr) + size > RDRAM_SIZE) {
            fprintf(stderr, "replay: region %08X+%X does not fit\n", addr, size);
            return 2;
        }
        for (uint32_t i = 0; i < size; i++) {
            rdram[(addr + i) ^ 3] = cap[at + 8 + i];
        }
        at += 8 + size;
    }
    init_tables();
    memset(dmem, 0, sizeof(dmem));
    for (size_t i = 0; i < sizeof(ucode_data); i++) {
        dmem[i ^ 3] = ucode_data[i];
    }
    memcpy(&dmem[0xFC0], task, sizeof(task));
    RspExitReason reason = aspMain(rdram, task[4]);
    printf("%s, %zu DMA writes\n", exit_name(reason), dma_writes.size());
    if (reason != RspExitReason::Broke) {
        return 1;
    }
    std::sort(dma_writes.begin(), dma_writes.end());
    std::vector<std::pair<uint32_t, uint32_t>> merged;
    for (auto &w : dma_writes) {
        if (!merged.empty() && w.first <= merged.back().first + merged.back().second) {
            uint32_t end = std::max(merged.back().first + merged.back().second, w.first + w.second);
            merged.back().second = end - merged.back().first;
        } else {
            merged.push_back(w);
        }
    }
    FILE *f = fopen(argv[2], "wb");
    if (f == nullptr) {
        fprintf(stderr, "replay: cannot write %s\n", argv[2]);
        return 2;
    }
    fwrite("RS64RPL1", 1, 8, f);
    put_be32(f, uint32_t(merged.size()));
    for (auto &m : merged) {
        put_be32(f, m.first | high);
        put_be32(f, m.second);
        for (uint32_t i = 0; i < m.second; i++) {
            fputc(rdram[(m.first + i) ^ 3], f);
        }
    }
    fclose(f);
    return 0;
}
