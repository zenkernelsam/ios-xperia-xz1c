// SPDX-License-Identifier: BSD-2-Clause
// Stage 4 P2: Pure C/C++ MTLHeap pool allocator, alignment/overflow rules,
// and defensive device entrypoint error contracts (shared by ARM64 MetalResources.mm
// and host ASan+UBSan unit tests).
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include <algorithm>
#include <vector>
#endif

#define SWEET_MTL_HEAP_ALIGNMENT            UINT64_C(64)
#define SWEET_MTL_HEAP_MAX_SIZE             (UINT64_C(256) << 20)

#define SWEET_MTL_HEAP_TYPE_AUTOMATIC       UINT64_C(0)
#define SWEET_MTL_HEAP_TYPE_PLACEMENT       UINT64_C(1)

#define SWEET_MTL_STORAGE_MODE_SHARED       UINT64_C(0)
#define SWEET_MTL_STORAGE_MODE_MANAGED      UINT64_C(1)
#define SWEET_MTL_STORAGE_MODE_PRIVATE      UINT64_C(2)
#define SWEET_MTL_STORAGE_MODE_MEMORYLESS   UINT64_C(3)

#define SWEET_MTL_PURGEABLE_KEEP_CURRENT    UINT64_C(1)
#define SWEET_MTL_PURGEABLE_NON_VOLATILE    UINT64_C(2)
#define SWEET_MTL_PURGEABLE_VOLATILE        UINT64_C(3)
#define SWEET_MTL_PURGEABLE_EMPTY           UINT64_C(4)

/* Canonical iOS 16 Metal error codes mirrored for host-side verification. */
#define SWEET_MTL_LIBRARY_ERR_COMPILE_FAILURE        UINT64_C(3)
#define SWEET_MTL_BINARY_ARCHIVE_ERR_INVALID_FILE    UINT64_C(1)
#define SWEET_MTL_BINARY_ARCHIVE_ERR_COMPILE_FAILURE UINT64_C(3)
#define SWEET_MTL_CAPTURE_ERR_NOT_SUPPORTED          UINT64_C(1)

#ifdef __cplusplus
extern "C" {
#endif

static inline bool sweet_metal_heap_is_pow2(uint64_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static inline bool sweet_metal_heap_align_up(uint64_t value, uint64_t align, uint64_t *out)
{
    if (out)
        *out = 0u;
    if (!sweet_metal_heap_is_pow2(align))
        return false;
    uint64_t mask = align - 1u;
    if (value > UINT64_MAX - mask)
        return false;
    uint64_t aligned = (value + mask) & ~mask;
    if (out)
        *out = aligned;
    return true;
}

static inline bool sweet_metal_heap_descriptor_valid(
    uint64_t size,
    uint64_t storage_mode,
    uint64_t cpu_cache_mode,
    uint64_t hazard_mode,
    uint64_t heap_type,
    uint64_t *aligned_size_out)
{
    if (aligned_size_out)
        *aligned_size_out = 0u;
    if (size == 0u || size > SWEET_MTL_HEAP_MAX_SIZE)
        return false;
    if (storage_mode != SWEET_MTL_STORAGE_MODE_SHARED &&
        storage_mode != SWEET_MTL_STORAGE_MODE_PRIVATE)
        return false;
    if (cpu_cache_mode > 1u)
        return false;
    if (hazard_mode > 2u)
        return false;
    if (heap_type != SWEET_MTL_HEAP_TYPE_AUTOMATIC &&
        heap_type != SWEET_MTL_HEAP_TYPE_PLACEMENT)
        return false;
    uint64_t aligned = 0u;
    if (!sweet_metal_heap_align_up(size, SWEET_MTL_HEAP_ALIGNMENT, &aligned) ||
        aligned == 0u || aligned > SWEET_MTL_HEAP_MAX_SIZE)
        return false;
    if (aligned_size_out)
        *aligned_size_out = aligned;
    return true;
}

static inline bool sweet_metal_heap_resource_options_valid(uint64_t options)
{
    /* Bits [0..3]: cpuCacheMode (0..1); [4..7]: storageMode (0=Shared or 2=Private); [8..9]: hazardTrackingMode (0..2). */
    if (options & ~UINT64_C(0x33f))
        return false;
    uint64_t cpu = options & UINT64_C(0xf);
    uint64_t storage = (options >> 4) & UINT64_C(0xf);
    uint64_t hazard = (options >> 8) & UINT64_C(0x3);
    if (cpu > 1u || hazard > 2u)
        return false;
    if (storage != SWEET_MTL_STORAGE_MODE_SHARED &&
        storage != SWEET_MTL_STORAGE_MODE_PRIVATE)
        return false;
    return true;
}

static inline bool sweet_metal_heap_buffer_size_and_align(
    uint64_t length,
    uint64_t options,
    uint64_t *size_out,
    uint64_t *align_out)
{
    if (size_out)
        *size_out = 0u;
    if (align_out)
        *align_out = 0u;
    if (length == 0u || length > SWEET_MTL_HEAP_MAX_SIZE)
        return false;
    if (!sweet_metal_heap_resource_options_valid(options))
        return false;
    uint64_t aligned = 0u;
    if (!sweet_metal_heap_align_up(length, SWEET_MTL_HEAP_ALIGNMENT, &aligned) ||
        aligned == 0u || aligned > SWEET_MTL_HEAP_MAX_SIZE)
        return false;
    if (size_out)
        *size_out = aligned;
    if (align_out)
        *align_out = SWEET_MTL_HEAP_ALIGNMENT;
    return true;
}

static inline bool sweet_metal_heap_resource_options_compatible(
    uint64_t heap_storage_mode,
    uint64_t heap_hazard_mode,
    uint64_t req_options,
    uint64_t *effective_options_out)
{
    if (effective_options_out)
        *effective_options_out = 0u;
    if (!sweet_metal_heap_resource_options_valid(req_options))
        return false;
    uint64_t req_storage = (req_options >> 4) & UINT64_C(0xf);
    if (req_storage != heap_storage_mode)
        return false;
    uint64_t req_hazard = (req_options >> 8) & UINT64_C(0x3);
    uint64_t eff_hazard = req_hazard != 0u ? req_hazard : (heap_hazard_mode != 0u ? heap_hazard_mode : UINT64_C(2));
    uint64_t eff = (heap_storage_mode << 4) | (eff_hazard << 8);
    if (effective_options_out)
        *effective_options_out = eff;
    return true;
}

static inline uint64_t sweet_metal_heap_purgeable_transition(
    uint64_t current_state,
    uint64_t requested_state,
    uint64_t *next_state_out)
{
    if (next_state_out)
        *next_state_out = current_state;
    if (current_state < SWEET_MTL_PURGEABLE_NON_VOLATILE ||
        current_state > SWEET_MTL_PURGEABLE_EMPTY)
        return 0u;
    if (requested_state < SWEET_MTL_PURGEABLE_KEEP_CURRENT ||
        requested_state > SWEET_MTL_PURGEABLE_EMPTY)
        return 0u;
    if (next_state_out)
        *next_state_out = (requested_state == SWEET_MTL_PURGEABLE_KEEP_CURRENT) ? current_state : requested_state;
    return current_state;
}

#ifdef __cplusplus
}

struct SweetMetalHeapFreeSpan {
    uint64_t offset;
    uint64_t size;
};

struct SweetMetalHeapAllocRecord {
    uint64_t token;
    uint64_t offset;
    uint64_t size;
    uint64_t backing_bytes;
    bool placement;
    bool range_active;
};

/* Coalescing free-list + bump / placement sub-allocator for SweetMTLHeap.
 * Thread safety is provided by the owning Objective-C NSLock. */
class SweetMetalHeapPool {
public:
    SweetMetalHeapPool()
        : capacity_(0u), heap_type_(SWEET_MTL_HEAP_TYPE_AUTOMATIC),
          used_size_(0u), allocated_backing_(0u), next_token_(1u) {}

    bool init(uint64_t capacity, uint64_t heap_type = SWEET_MTL_HEAP_TYPE_AUTOMATIC)
    {
        if (capacity == 0u || capacity > SWEET_MTL_HEAP_MAX_SIZE || (capacity & (SWEET_MTL_HEAP_ALIGNMENT - 1u)) != 0u)
            return false;
        if (heap_type != SWEET_MTL_HEAP_TYPE_AUTOMATIC && heap_type != SWEET_MTL_HEAP_TYPE_PLACEMENT)
            return false;
        capacity_ = capacity;
        heap_type_ = heap_type;
        used_size_ = 0u;
        allocated_backing_ = 0u;
        next_token_ = 1u;
        active_.clear();
        free_list_.clear();
        free_list_.push_back(SweetMetalHeapFreeSpan{0u, capacity_});
        return true;
    }

    uint64_t capacity() const { return capacity_; }
    uint64_t heap_type() const { return heap_type_; }
    uint64_t used_size() const { return used_size_; }
    uint64_t current_allocated_size() const { return allocated_backing_; }
    size_t active_count() const { return active_.size(); }
    size_t free_span_count() const { return free_list_.size(); }

    uint64_t max_available_size(uint64_t alignment) const
    {
        if (capacity_ == 0u || !sweet_metal_heap_is_pow2(alignment))
            return 0u;
        uint64_t eff_align = alignment < SWEET_MTL_HEAP_ALIGNMENT ? SWEET_MTL_HEAP_ALIGNMENT : alignment;
        if (heap_type_ == SWEET_MTL_HEAP_TYPE_PLACEMENT)
            return capacity_;
        uint64_t best = 0u;
        for (const auto &span : free_list_) {
            uint64_t span_end = span.offset + span.size;
            uint64_t aligned_start = 0u;
            if (!sweet_metal_heap_align_up(span.offset, eff_align, &aligned_start))
                continue;
            if (aligned_start < span_end) {
                uint64_t avail = span_end - aligned_start;
                if (avail > best)
                    best = avail;
            }
        }
        return best;
    }

    bool allocate(
        uint64_t size,
        uint64_t alignment,
        uint64_t *offset_out,
        uint64_t *aligned_size_out,
        uint64_t *token_out)
    {
        if (offset_out) *offset_out = 0u;
        if (aligned_size_out) *aligned_size_out = 0u;
        if (token_out) *token_out = 0u;
        if (capacity_ == 0u || size == 0u || !sweet_metal_heap_is_pow2(alignment))
            return false;
        uint64_t eff_align = alignment < SWEET_MTL_HEAP_ALIGNMENT ? SWEET_MTL_HEAP_ALIGNMENT : alignment;
        uint64_t aligned_size = 0u;
        if (!sweet_metal_heap_align_up(size, SWEET_MTL_HEAP_ALIGNMENT, &aligned_size) ||
            aligned_size == 0u || aligned_size > capacity_)
            return false;

        for (size_t i = 0; i < free_list_.size(); ++i) {
            SweetMetalHeapFreeSpan span = free_list_[i];
            uint64_t span_end = span.offset + span.size;
            uint64_t aligned_start = 0u;
            if (!sweet_metal_heap_align_up(span.offset, eff_align, &aligned_start))
                continue;
            if (aligned_start < span.offset || aligned_start > span_end)
                continue;
            if (aligned_size > span_end - aligned_start)
                continue;

            uint64_t alloc_end = aligned_start + aligned_size;
            bool has_prefix = aligned_start > span.offset;
            bool has_suffix = alloc_end < span_end;
            if (has_prefix && has_suffix) {
                free_list_[i] = SweetMetalHeapFreeSpan{span.offset, aligned_start - span.offset};
                free_list_.insert(free_list_.begin() + (ptrdiff_t)(i + 1),
                    SweetMetalHeapFreeSpan{alloc_end, span_end - alloc_end});
            } else if (has_prefix) {
                free_list_[i] = SweetMetalHeapFreeSpan{span.offset, aligned_start - span.offset};
            } else if (has_suffix) {
                free_list_[i] = SweetMetalHeapFreeSpan{alloc_end, span_end - alloc_end};
            } else {
                free_list_.erase(free_list_.begin() + (ptrdiff_t)i);
            }

            uint64_t token = next_token_++;
            active_.push_back(SweetMetalHeapAllocRecord{token, aligned_start, aligned_size, 0u, false, true});
            used_size_ += aligned_size;
            if (offset_out) *offset_out = aligned_start;
            if (aligned_size_out) *aligned_size_out = aligned_size;
            if (token_out) *token_out = token;
            return true;
        }
        return false;
    }

    bool allocate_at_offset(
        uint64_t offset,
        uint64_t size,
        uint64_t alignment,
        uint64_t *aligned_size_out,
        uint64_t *token_out)
    {
        if (aligned_size_out) *aligned_size_out = 0u;
        if (token_out) *token_out = 0u;
        if (capacity_ == 0u || heap_type_ != SWEET_MTL_HEAP_TYPE_PLACEMENT)
            return false;
        if (size == 0u || !sweet_metal_heap_is_pow2(alignment))
            return false;
        uint64_t eff_align = alignment < SWEET_MTL_HEAP_ALIGNMENT ? SWEET_MTL_HEAP_ALIGNMENT : alignment;
        if ((offset % eff_align) != 0u)
            return false;
        uint64_t aligned_size = 0u;
        if (!sweet_metal_heap_align_up(size, SWEET_MTL_HEAP_ALIGNMENT, &aligned_size) ||
            aligned_size == 0u)
            return false;
        if (offset > capacity_ || aligned_size > capacity_ - offset)
            return false;

        uint64_t token = next_token_++;
        active_.push_back(SweetMetalHeapAllocRecord{token, offset, aligned_size, 0u, true, true});
        recompute_placement_used_();
        if (aligned_size_out) *aligned_size_out = aligned_size;
        if (token_out) *token_out = token;
        return true;
    }

    bool set_backing_bytes(uint64_t token, uint64_t backing_bytes)
    {
        for (auto &rec : active_) {
            if (rec.token == token) {
                allocated_backing_ = allocated_backing_ - rec.backing_bytes + backing_bytes;
                rec.backing_bytes = backing_bytes;
                return true;
            }
        }
        return false;
    }

    bool make_aliasable(uint64_t token)
    {
        for (auto &rec : active_) {
            if (rec.token == token) {
                if (!rec.range_active)
                    return true;
                rec.range_active = false;
                if (rec.placement) {
                    recompute_placement_used_();
                } else {
                    return_free_span_(rec.offset, rec.size);
                    used_size_ -= rec.size;
                }
                return true;
            }
        }
        return false;
    }

    bool release_allocation(uint64_t token)
    {
        for (size_t i = 0; i < active_.size(); ++i) {
            if (active_[i].token == token) {
                SweetMetalHeapAllocRecord rec = active_[i];
                active_.erase(active_.begin() + (ptrdiff_t)i);
                allocated_backing_ -= rec.backing_bytes;
                if (rec.range_active) {
                    if (rec.placement) {
                        recompute_placement_used_();
                    } else {
                        return_free_span_(rec.offset, rec.size);
                        used_size_ -= rec.size;
                    }
                }
                return true;
            }
        }
        return false;
    }

private:
    void return_free_span_(uint64_t offset, uint64_t size)
    {
        if (size == 0u)
            return;
        size_t pos = 0;
        while (pos < free_list_.size() && free_list_[pos].offset < offset)
            ++pos;
        free_list_.insert(free_list_.begin() + (ptrdiff_t)pos, SweetMetalHeapFreeSpan{offset, size});
        if (pos > 0) {
            auto &prev = free_list_[pos - 1];
            auto &curr = free_list_[pos];
            if (prev.offset + prev.size == curr.offset) {
                prev.size += curr.size;
                free_list_.erase(free_list_.begin() + (ptrdiff_t)pos);
                --pos;
            }
        }
        if (pos + 1 < free_list_.size()) {
            auto &curr = free_list_[pos];
            auto &next = free_list_[pos + 1];
            if (curr.offset + curr.size == next.offset) {
                curr.size += next.size;
                free_list_.erase(free_list_.begin() + (ptrdiff_t)(pos + 1));
            }
        }
    }

    void recompute_placement_used_()
    {
        std::vector<SweetMetalHeapFreeSpan> spans;
        spans.reserve(active_.size());
        for (const auto &rec : active_) {
            if (rec.placement && rec.range_active && rec.size > 0u)
                spans.push_back(SweetMetalHeapFreeSpan{rec.offset, rec.size});
        }
        if (spans.empty()) {
            used_size_ = 0u;
            return;
        }
        std::sort(spans.begin(), spans.end(),
            [](const SweetMetalHeapFreeSpan &a, const SweetMetalHeapFreeSpan &b) {
                return a.offset < b.offset;
            });
        uint64_t total = 0u;
        uint64_t cur_start = spans[0].offset;
        uint64_t cur_end = spans[0].offset + spans[0].size;
        for (size_t i = 1; i < spans.size(); ++i) {
            uint64_t s = spans[i].offset;
            uint64_t e = s + spans[i].size;
            if (s <= cur_end) {
                if (e > cur_end) cur_end = e;
            } else {
                total += (cur_end - cur_start);
                cur_start = s;
                cur_end = e;
            }
        }
        total += (cur_end - cur_start);
        used_size_ = total;
    }

    uint64_t capacity_;
    uint64_t heap_type_;
    uint64_t used_size_;
    uint64_t allocated_backing_;
    uint64_t next_token_;
    std::vector<SweetMetalHeapFreeSpan> free_list_;
    std::vector<SweetMetalHeapAllocRecord> active_;
};
#endif
