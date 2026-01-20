/**
* Copyright (c) 2025 Huawei Technologies Co., Ltd.
* This program is free software, you can redistribute it and/or modify it under the terms and conditions of
* CANN Open Software License Agreement Version 2.0 (the "License").
* Please refer to the License for details. You may not use this file except in compliance with the License.
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
* INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
* See LICENSE in the root of the software repository for the full text of the License.
*/

/*!
 * \file kernel_utils.cpp
 * \brief
 */
#if ASCENDC_CPU_DEBUG
#include <string>
#include <fstream>
#include <unistd.h>
#include <execinfo.h>
#include <climits>
#include <fcntl.h>
#include "securec.h"
#include "ascendc_log.h"
#include "model/model_factory.h"
#include "kernel_common.h"
#include "kernel_process_lock.h"
#include "stub_def.h"
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
#include "dav_m510/kfc/kfc_log.h"
#else
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
#include "dav_c310/kfc/kfc_log.h"
#endif
#endif

namespace {
std::string FormatEvent(int32_t w)
{
    std::map<int32_t, std::string> pipeStr = {
        {static_cast<int32_t>(PIPE_V), "PIPE_V"},
        {static_cast<int32_t>(PIPE_M), "PIPE_M"},
        {static_cast<int32_t>(PIPE_S), "PIPE_S"},
        {static_cast<int32_t>(PIPE_MTE1), "PIPE_MTE1"},
        {static_cast<int32_t>(PIPE_MTE2), "PIPE_MTE2"},
        {static_cast<int32_t>(PIPE_MTE3), "PIPE_MTE3"},
#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ != 1001) && (__NPU_ARCH__ != 2002))
        {static_cast<int32_t>(PIPE_FIX), "PIPE_FIX"},
#endif
    };
    if (pipeStr.find(w) != pipeStr.end()) {
        return pipeStr[w];
    }
    return "";
}

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
class EventIDPairedChecker {
public:
    bool IsValidForSetFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID);
    bool IsValidForWaitFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID);
    void UpdateStateAfterSetFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID);
    void UpdateStateAfterWaitFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID);
    void IsResidualState();
    void Reset();

    static EventIDPairedChecker &GetInstance()
    {
        static EventIDPairedChecker checker;
        return checker;
    }

private:
    struct EventIDInfo {
        pipe_t srcPipe;
        pipe_t dstPipe;
        event_t eventID;
        bool operator<(const EventIDInfo &other) const
        {
            uint32_t thisValue = ((static_cast<uint32_t>(this->srcPipe)) << 0x10) |
                                 ((static_cast<uint32_t>(this->dstPipe)) << 0x8) |
                                   static_cast<uint32_t>(this->eventID);
            uint32_t otherValue = ((static_cast<uint32_t>(other.srcPipe)) << 0x10) |
                                  ((static_cast<uint32_t>(other.dstPipe)) << 0x8) |
                                    static_cast<uint32_t>(other.eventID);
            return thisValue < otherValue;
        }
    };

    EventIDPairedChecker() = default;
    std::map<EventIDInfo, int32_t> eventIdState_;
};

bool EventIDPairedChecker::IsValidForSetFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID)
{
    EventIDInfo key = {srcPipe, dstPipe, eventID};
    if ((eventIdState_.count(key) == 0) || (eventIdState_[key] == 0)) {
        return true;
    }
    return false;
}

bool EventIDPairedChecker::IsValidForWaitFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID)
{
    EventIDInfo key = {srcPipe, dstPipe, eventID};
    if (eventIdState_.find(key) != eventIdState_.end() && eventIdState_[key] == 1) {
        return true;
    }
    return false;
}

void EventIDPairedChecker::UpdateStateAfterSetFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID)
{
    EventIDInfo key = {srcPipe, dstPipe, eventID};
    eventIdState_[key] = 1;
}

void EventIDPairedChecker::UpdateStateAfterWaitFlag(pipe_t srcPipe, pipe_t dstPipe, event_t eventID)
{
    EventIDInfo key = {srcPipe, dstPipe, eventID};
    eventIdState_[key] = 0;
}

void EventIDPairedChecker::IsResidualState()
{
    for (const auto &ele : eventIdState_) {
        if (ele.second != 0) {
            ASCENDC_ASSERT(false, { KERNEL_LOG(KERNEL_ERROR,
                "the remaining set flag (src pipe:%s, dst pipe: %s, event_id: %d) will cause undefined behavior, "
                "set flag and wait flag should be paired.",
                FormatEvent(ele.first.srcPipe).c_str(), FormatEvent(ele.first.dstPipe).c_str(),
                static_cast<int32_t>(ele.first.eventID));
            });
        }
    }
}

void EventIDPairedChecker::Reset()
{
    eventIdState_.clear();
}
#endif
}  // namespace

__aicore__ __gm__ uint8_t* __gm__ GetSysWorkSpacePtr()
{
    return g_sysWorkspaceReserved;
}

[[deprecated(
    "NOTICE: SetSysWorkSpacePtr has been deprecated and will be removed in the next version.")]]
__aicore__ void SetSysWorkSpacePtr(__gm__ uint8_t* workspace)
{
    g_sysWorkspaceReserved = workspace;
}

namespace bisheng {
namespace cce {
int8_t abs(int8_t in)
{
    return ::abs(in);
}

int16_t abs(int16_t in)
{
    return ::abs(in);
}

int32_t abs(int32_t in)
{
    return ::abs(in);
}

int64_t abs(int64_t in)
{
    return ::abs(in);
}

float abs(float in)
{
    return ::abs(in);
}

int64_t sqrt(int64_t in)
{
    return ::sqrt(in);
}

float sqrt(float in)
{
    return ::sqrt(in);
}
}
}

namespace AscendC {
constexpr int32_t BT_MAX = 8 * 1024;
constexpr float FP16_MAX = 65504;
constexpr float FP16_MIN = -65504;
constexpr float FP16_UNDER = 0.0000000596f;
constexpr int64_t S32_MAX = 2147483647;
constexpr int64_t S32_MIN = -2147483648;
int32_t TensorWriteFile(const std::string& fileName, const void* buffer, size_t size)
{
    if (fileName.empty()) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "error: file name is empty");
        return -1;
    }
    char resolvedPath[PATH_MAX] = { 0 };
    if (realpath(fileName.c_str(), resolvedPath) == nullptr) {
        ASCENDC_LOG(ASCENDC_LOG_WARN, "warn: realpath return nullptr");
    }
    ASCENDC_LOG(ASCENDC_LOG_INFO, "WriteFile(): file name = '%s', size = %zu", resolvedPath, size);

    if ((buffer == nullptr) || (size == 0)) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "error: buffer is nullptr");
        return -1;
    }

    int fd = open(resolvedPath, O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    if (fd == -1) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "error: can't open file: %s", resolvedPath);
        return -1;
    }
    ssize_t cnt = write(fd, buffer, size);
    if (static_cast<size_t>(cnt) < size) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "error: write size %d\n", static_cast<int32_t>(cnt));
        close(fd);
        return -1;
    }
    close(fd);

    return 0;
}

template <typename T> std::string ScalarToString(T scalarValue)
{
    return std::to_string(scalarValue);
}

template std::string ScalarToString(int8_t scalarValue);
template std::string ScalarToString(uint8_t scalarValue);
template std::string ScalarToString(int16_t scalarValue);
template std::string ScalarToString(uint16_t scalarValue);
template std::string ScalarToString(float scalarValue);
template std::string ScalarToString(int32_t scalarValue);
template std::string ScalarToString(uint32_t scalarValue);
template std::string ScalarToString(int64_t scalarValue);
template std::string ScalarToString(uint64_t scalarValue);
template std::string ScalarToString(bfloat16_t scalarValue);

template <typename T> uint64_t GetScalarBitcode(T scalarValue)
{
    union ScalarBitcode {
        constexpr ScalarBitcode() {}
        T input;
        uint64_t output;
    } data;

    data.input = scalarValue;

    return data.output;
}

template uint64_t GetScalarBitcode(int8_t scalarValue);
template uint64_t GetScalarBitcode(uint8_t scalarValue);
template uint64_t GetScalarBitcode(int16_t scalarValue);
template uint64_t GetScalarBitcode(uint16_t scalarValue);
template uint64_t GetScalarBitcode(half scalarValue);
template uint64_t GetScalarBitcode(float scalarValue);
template uint64_t GetScalarBitcode(int32_t scalarValue);
template uint64_t GetScalarBitcode(uint32_t scalarValue);
template uint64_t GetScalarBitcode(int64_t scalarValue);
template uint64_t GetScalarBitcode(uint64_t scalarValue);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) ||                       \
     (__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113)) 
template uint64_t GetScalarBitcode(bfloat16_t scalarValue);
#endif

void SetModelDeqTensor(void* deqTensor)
{
    AscendC::ModelFactory::Instance().deqTensor_ = deqTensor;
}
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3002
void SetEleSrcPara(uint64_t baseAddr)
{
    AscendC::ModelFactory::Instance().SetEleSrcParaAddr(baseAddr);
}
#endif
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
void SetVbiSrc0Param(half* vbiSrc0Ptr, int32_t vbiSrc0Size)
{
    AscendC::ModelFactory::Instance().vbiSrc0Ptr_ = vbiSrc0Ptr;
    AscendC::ModelFactory::Instance().vbiSrc0Size_ = vbiSrc0Size;
}
void SetUnzipCompressedLen(uint32_t compressedLength)
{
    AscendC::ModelFactory::Instance().SetUnzipSrcLen(compressedLength);
}
#endif

void SetModelGatherbSrc0Tensor(uint64_t src0, const uint32_t length)
{
    AscendC::ModelFactory::Instance().SetGatherSrcTensor(src0, length);
}

void SetModelScatterDst0Tensor(uint64_t dst0, const uint32_t length)
{
    AscendC::ModelFactory::Instance().SetScatterDstTensor(dst0, length);
}

void set_fmatrix(uint64_t sprFMatrix)
{
    AscendC::ModelFactory::Instance().SetSprFMatrix(sprFMatrix);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fmatrix(%lu);", sprFMatrix);
}

void set_deqscale(half sprDeqScale)
{
    AscendC::ModelFactory::Instance().SetSprDeqScale(GetScalarBitcode(sprDeqScale));
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_deqscale((half)%f);", sprDeqScale.ToFloat());
}

void set_deqscale(uint64_t sprDeqScale)
{
    AscendC::ModelFactory::Instance().SetSprDeqScale(sprDeqScale);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_deqscale(%lu);", sprDeqScale);
}

template <typename T>
void SetPaddingPv(T padValue)
{
    ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetSprPadding(static_cast<uint64_t>(GetScalarBitcodeValue(padValue)));
}
#define REGISTER_SET_PADDING(VALUE_TYPE)                                                                \
    void set_padding(VALUE_TYPE padValue)                                                               \
    {                                                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(padValue=%s);", __func__, ScalarToString(padValue).c_str()); \
        SetPaddingPv<VALUE_TYPE>(padValue);                                                             \
    }
REGISTER_SET_PADDING(uint16_t);
REGISTER_SET_PADDING(int16_t);
REGISTER_SET_PADDING(half);
REGISTER_SET_PADDING(uint64_t);

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2002 || __NPU_ARCH__ == 2201)
void set_lrelu_alpha(float scaleValue)
{
    union FloatToU32 {
        float f;
        uint32_t u;
    } cvt;
    cvt.f = scaleValue;
    uint64_t config = 0;
    uint32_t tmp = cvt.u;
    config = config | tmp;
    AscendC::ModelFactory::Instance().SetLreluAlpha(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_lrelu_alpha(%f);", scaleValue);
}

void set_lrelu_alpha(half scaleValue)
{
    uint64_t config = 0;
    uint16_t tmp = *(uint16_t*)&scaleValue;
    config = config | tmp;
    AscendC::ModelFactory::Instance().SetLreluAlpha(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_lrelu_alpha(%f);", scaleValue.ToFloat());
}

void __ib_set_stub(int32_t blockIdx, int32_t eventID, bool isAIVOnly)
{
    (void)(blockIdx);
    (void)(eventID);
    (void)(isAIVOnly);
}

void __ib_wait_stub(int32_t blockIdx, int32_t eventID, bool isAIVOnly)
{
    (void)(blockIdx);
    (void)(eventID);
    (void)(isAIVOnly);
}

void __sync_all_stub(int32_t usedCores, bool isAIVOnly)
{
    (void)(usedCores);
    (void)(isAIVOnly);
}

#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void set_fmatrix_b(uint64_t sprFMatrixB)
{
    AscendC::ModelFactory::Instance().SetSprFMatrixB(sprFMatrixB);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fmatrix_b(%lu);", sprFMatrixB);
}

void set_quant_pre(uint64_t sprQuantPre)
{
    AscendC::ModelFactory::Instance().SetSprQuantPre(sprQuantPre);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_quant_pre(%lu);", sprQuantPre);
}

void set_fpc(uint64_t sprFpc)
{
    AscendC::ModelFactory::Instance().SetSprFpc(sprFpc);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fpc(%lu);", sprFpc);
}

void set_nd_para(uint64_t sprNdPara)
{
    g_fixpipeNdNzParam = sprNdPara;
    AscendC::ModelFactory::Instance().SetSprNdPara(sprNdPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_nd_para(%lu);", sprNdPara);
}
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3002
void set_fix_clip_relu(uint64_t clipReluPre)
{
    AscendC::ModelFactory::Instance().SetClipReluPre(clipReluPre);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fix_clip_relu(%lu);", clipReluPre);
}
void set_fixp_addr(uint64_t fixPipeAddr)
{
    AscendC::ModelFactory::Instance().SetFixPipeAddr(fixPipeAddr);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fix_pipe_addr(%lu);", fixPipeAddr);
}
#endif

#if defined(ASCENDC_CPU_DEBUG) && defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || (__NPU_ARCH__ == 3101) || __NPU_ARCH__ == 5102)
int64_t GetBlockIdxSplitCore()
{
    if ASCEND_IS_AIV {
        return block_idx * g_taskRation + sub_block_idx;
    }
    return block_idx;
}

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
void SetIndexMatrix(void* indexMatrix)
{
    AscendC::ModelFactory::Instance().indexMatrix_ = indexMatrix;
}
#endif

bool CheckFftsCounterMode0(uint64_t flagID)
{
    if ASCEND_IS_AIC {
        for (uint32_t i = GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM;
            i < block_num + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM; ++i) {
            if (g_syncCounterFfts[i][flagID] < 1) {
                return false;
            }
        }
        return true;
    } else if ASCEND_IS_AIV {
        uint32_t aivBlockNum = g_kernelMode == KernelMode::AIV_MODE ? block_num : block_num * AIV_IN_GROUP_CORE_NUM;
        for (uint32_t i = 0; i < aivBlockNum; ++i) {
            if (g_syncCounterFfts[i][flagID] < 1) {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool CheckFftsCounterMode1(uint64_t flagID, int blockIdx)
{
    return g_syncCounterFfts[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM][flagID] > 0 &&
        g_syncCounterFfts[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM + 1][flagID] > 0;
}

bool SyncEachcoreCounterMode0(uint64_t flagID)
{
    if ASCEND_IS_AIC {
        for (uint32_t i = GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM;
            i < block_num + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM; ++i) {
            g_syncCounterFfts[i][flagID]--;
            g_syncCounterEachcore[i][flagID]++;
        }
        return true;
    } else if ASCEND_IS_AIV {
        uint32_t aivBlockNum = g_kernelMode == KernelMode::AIV_MODE ? block_num : block_num * AIV_IN_GROUP_CORE_NUM;
        for (uint32_t i = 0; i < aivBlockNum; ++i) {
            g_syncCounterFfts[i][flagID]--;
            g_syncCounterEachcore[i][flagID]++;
        }
        return true;
    }
    return false;
}
#endif

bool SyncEachcoreCounterMode1(uint64_t flagID, int blockIdx)
{
    g_syncCounterFfts[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM][flagID]--;
    g_syncCounterFfts[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM + 1][flagID]--;
    g_syncCounterEachcore[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM][flagID]++;
    g_syncCounterEachcore[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM + 1][flagID]++;
    return false;
}

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102 )
void ffts_cross_core_sync(pipe_t pipe, uint64_t config)
{
    (void)pipe;
    (void)config;
    return;
}
void wait_flag_dev(int64_t flagID)
{
    (void)flagID;
    return;
}
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || (__NPU_ARCH__ == 3101))
void ffts_cross_core_sync(pipe_t pipe, uint64_t config)
{
    (void)(pipe);
    ProcessLock::GetProcessLock()->Write();
    uint64_t fftsMode = FFTS_MODE_BITS & (config >> FFTS_MODE_CONFIG_BIT_POSITION);
    uint64_t fftsFlagID = FFTS_FLAG_BITS & (config >> FFTS_FLAG_CONFIG_BIT_POSITION);
    int64_t blockIdx = GetBlockIdxSplitCore();
    switch (fftsMode) {
        case INTER_BLOCK_MODE: {
            if ASCEND_IS_AIC {
                g_syncCounterFfts[blockIdx + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM][fftsFlagID]++;
                if (CheckFftsCounterMode0(fftsFlagID)) {
                    SyncEachcoreCounterMode0(fftsFlagID);
                }
            } else if ASCEND_IS_AIV {
                g_syncCounterFfts[blockIdx][fftsFlagID]++;
                if (CheckFftsCounterMode0(fftsFlagID)) {
                    SyncEachcoreCounterMode0(fftsFlagID);
                }
            }
            break;
        }
        case INTER_SUBBLOCK_MODE: {
            ASCENDC_ASSERT((g_kernelMode == KernelMode::MIX_MODE),
                { KERNEL_LOG(KERNEL_ERROR, "error:ffts INTER_SUBBLOCK_MODE can only run with MIX_MODE!");
                ProcessLock::GetProcessLock()->Unlock(); });
            ASCENDC_ASSERT((g_coreType != AIC),
                { KERNEL_LOG(KERNEL_ERROR, "error:ffts INTER_SUBBLOCK_MODE can't run on AIC");
                ProcessLock::GetProcessLock()->Unlock(); });
            if ASCEND_IS_AIV {
                g_syncCounterFfts[blockIdx][fftsFlagID]++;
                if (CheckFftsCounterMode1(fftsFlagID, blockIdx)) {
                    SyncEachcoreCounterMode1(fftsFlagID, blockIdx);
                }
            }
            break;
        }
        case INTRA_GROUP_MODE: {
            ASCENDC_ASSERT((g_kernelMode == KernelMode::MIX_MODE),
                { KERNEL_LOG(KERNEL_ERROR, "error:ffts INTRA_GROUP_MODE can only run with MIX_MODE!");
                ProcessLock::GetProcessLock()->Unlock(); });
            if ASCEND_IS_AIC {
                g_syncCounterEachcore[blockIdx * AIV_IN_GROUP_CORE_NUM][fftsFlagID]++;
                g_syncCounterEachcore[blockIdx * AIV_IN_GROUP_CORE_NUM + 1][fftsFlagID]++;
            } else if ASCEND_IS_AIV {
                g_syncCounterFfts[blockIdx][fftsFlagID]++;
                if (CheckFftsCounterMode1(fftsFlagID, blockIdx)) {
                    g_syncCounterFfts[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM][fftsFlagID]--;
                    g_syncCounterFfts[blockIdx / AIV_IN_GROUP_CORE_NUM * AIV_IN_GROUP_CORE_NUM + 1][fftsFlagID]--;
                    g_syncCounterEachcore
                        [blockIdx / AIV_IN_GROUP_CORE_NUM + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM][fftsFlagID]++;
                }
            }
            break;
        }
        default:
            break;
    }
    ProcessLock::GetProcessLock()->Unlock();
}

void wait_flag_dev(int64_t flagID)
{
    ASCENDC_ASSERT((flagID < FLAG_NUM),
        { KERNEL_LOG(KERNEL_ERROR, "error:ffts flagID %ld exceeds number of ffts flags %d!", flagID, FLAG_NUM); });
    while (1) {
        ProcessLock::GetProcessLock()->Write();
        int64_t blockIdx = GetBlockIdxSplitCore();
        if (g_coreType == AIC &&
            g_syncCounterEachcore[blockIdx + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM][flagID] > 0) {
            g_syncCounterEachcore[blockIdx + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM][flagID]--;
            break;
        } else if (g_coreType == AIV && g_syncCounterEachcore[blockIdx][flagID] > 0) {
            g_syncCounterEachcore[blockIdx][flagID]--;
            break;
        }
        ProcessLock::GetProcessLock()->Unlock();
    }
    ProcessLock::GetProcessLock()->Unlock();
}
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void wait_flag_dev(pipe_t pipe, int64_t flagId)
{
    (void)pipe;
    wait_flag_dev(flagId);
}

void wait_flag_dev(pipe_t pipe, uint16_t flagId)
{
    (void)pipe;
    wait_flag_dev(flagId);
}

void set_intra_block(pipe_t pipe, uint64_t sync_id)
{
    (void)(pipe);
    ProcessLock::GetProcessLock()->Write();
    int64_t blockIdx = GetBlockIdxSplitCore();
    MIX_LOG("set_intra_block blockIdx: %ld pipe: %d sync_id: %lu", blockIdx, pipe, sync_id);

    ASCENDC_ASSERT((g_kernelMode == KernelMode::MIX_MODE), {
        KERNEL_LOG(KERNEL_ERROR, "error:ffts INTRA_GROUP_MODE can only run with MIX_MODE!");
        ProcessLock::GetProcessLock()->Unlock();
    });
    if ASCEND_IS_AIC {
        // aic set，根据sync_id是否大于16，决定对哪个v的位置+1
        if (sync_id >= FFTS_THRESHOLD) {
            // set to aiv1
            g_syncCounterEachcore[blockIdx * AIV_IN_GROUP_CORE_NUM + 1][sync_id - FFTS_THRESHOLD]++;
            MIX_LOG("g_syncCounterEachcore[%ld][%lu]: %u", blockIdx * AIV_IN_GROUP_CORE_NUM + 1, sync_id - FFTS_THRESHOLD,
                g_syncCounterEachcore[blockIdx * AIV_IN_GROUP_CORE_NUM + 1][sync_id - FFTS_THRESHOLD]);
        } else {
            g_syncCounterEachcore[blockIdx * AIV_IN_GROUP_CORE_NUM][sync_id]++;
            MIX_LOG("g_syncCounterEachcore[%ld][%lu]: %u", blockIdx * AIV_IN_GROUP_CORE_NUM, sync_id,
                g_syncCounterEachcore[blockIdx * AIV_IN_GROUP_CORE_NUM][sync_id]);
        }
    } else if ASCEND_IS_AIV {
        if (blockIdx % AIV_IN_GROUP_CORE_NUM == 0) {
            g_syncCounterEachcore[blockIdx / AIV_IN_GROUP_CORE_NUM + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM]
                                 [sync_id]++;
            MIX_LOG("g_syncCounterEachcore[%ld][%lu]: %u",
                blockIdx / AIV_IN_GROUP_CORE_NUM + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM, sync_id,
                g_syncCounterEachcore[blockIdx / AIV_IN_GROUP_CORE_NUM + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM]
                                     [sync_id]);
        } else {
            // aiv1
            g_syncCounterEachcore[blockIdx / AIV_IN_GROUP_CORE_NUM + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM]
                                 [sync_id + FFTS_THRESHOLD]++;
            MIX_LOG("g_syncCounterEachcore[%ld][%lu]: %u",
                blockIdx / AIV_IN_GROUP_CORE_NUM + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM, sync_id + FFTS_THRESHOLD,
                g_syncCounterEachcore[blockIdx / AIV_IN_GROUP_CORE_NUM + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM]
                                     [sync_id + FFTS_THRESHOLD]);
        }
    }
    ProcessLock::GetProcessLock()->Unlock();
}

void wait_intra_block(pipe_t pipe, uint64_t sync_id)
{
    (void)(pipe);
    int64_t blockIdx = GetBlockIdxSplitCore();
    MIX_LOG("wait_intra_block blockIdx: %ld pipe: %d sync_id: %lu", blockIdx, pipe, sync_id);
    ASCENDC_ASSERT((sync_id < FLAG_NUM), {
        KERNEL_LOG(KERNEL_ERROR, "error:sync_id %lu exceeds number of ffts flags %d!", sync_id, FLAG_NUM);
    });
    while (1) {
        ProcessLock::GetProcessLock()->Write();
        if ASCEND_IS_AIC {
            if (g_syncCounterEachcore[blockIdx + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM][sync_id] > 0) {
                MIX_LOG("g_syncCounterEachcore[%ld][%lu]: %u", blockIdx + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM,
                    sync_id, g_syncCounterEachcore[blockIdx + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM][sync_id]);
                g_syncCounterEachcore[blockIdx + GetMaxCoreNum() * AIV_IN_GROUP_CORE_NUM][sync_id]--;
                break;
            }
        } else if ASCEND_IS_AIV {
            if (g_syncCounterEachcore[blockIdx][sync_id] > 0) {
                MIX_LOG("g_syncCounterEachcore[%ld][%lu]: %u", blockIdx, sync_id,
                    g_syncCounterEachcore[blockIdx][sync_id]);
                g_syncCounterEachcore[blockIdx][sync_id]--;
                break;
            }
        }
        ProcessLock::GetProcessLock()->Unlock();
    }
    ProcessLock::GetProcessLock()->Unlock();
}

void get_buf(pipe_t pipe, uint8_t buf_id, bool mode)
{
    (void)(pipe);
    (void)(buf_id);
    (void)(mode);
    return;
}

void rls_buf(pipe_t pipe, uint8_t buf_id, bool mode)
{
    (void)(pipe);
    (void)(buf_id);
    (void)(mode);
    return;
}

uint32_t set_ub_addr_upper_bound(uint32_t bufferAddr, uint32_t dataLen)
{
    (void)dataLen;
    return bufferAddr;
}
#endif

void set_ffts_base_addr(uint64_t config)
{
    void* fftsAddr = reinterpret_cast<void*>(config);
    g_syncCounterFfts = (uint8_t(*)[FLAG_NUM])fftsAddr;
    g_syncCounterEachcore =
        (uint8_t(*)[FLAG_NUM])((uint8_t*)fftsAddr + GetMaxCoreNum() * MIX_IN_GROUP_CORE_NUM * FLAG_NUM);
}

void set_vector_mask(uint64_t mask1, uint64_t mask0)
{
    AscendC::ModelFactory::Instance().SetMaskLow(mask0);
    AscendC::ModelFactory::Instance().SetMaskHigh(mask1);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_vector_mask(%lu, %lu);", mask1, mask0);
}

void set_mask_count()
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetCounterMaskMode();
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mask_count();");
}

void set_mask_norm()
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetNormMaskMode();
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mask_norm();");
}

uint64_t sbitset1(uint64_t x, int64_t idx)
{
    uint64_t mask = 1ULL << static_cast<int8_t>(idx);
    x &= ~mask;
    x |= (1ULL << static_cast<int8_t>(idx));
    return x;
}

uint64_t sbitset0(uint64_t x, int64_t idx)
{
    uint64_t mask = 1ULL << static_cast<int8_t>(idx);
    x &= ~mask;
    return x;
}

int64_t sff0(uint64_t xnVal)
{
    constexpr uint64_t bitsOfUinT64 = 64;
    int64_t xdVal = 0;
    uint64_t i = 0;
    for (; i < bitsOfUinT64; i++) {
        if (((xnVal >> i) & 0x1) == 0) {
            xdVal = i;
            break;
        }
    }
    if (i == bitsOfUinT64) {
        xdVal = 0xffffffffffffffff;
    }
    return xdVal;
}

int64_t sff1(uint64_t xnVal)
{
    constexpr uint64_t bitsOfUinT64 = 64;
    int64_t xdVal = 0;
    uint64_t i = 0;
    for (; i < bitsOfUinT64; i++) {
        if (((xnVal >> i) & 0x1) == 1) {
            xdVal = i;
            break;
        }
    }
    if (i == bitsOfUinT64) {
        xdVal = 0xffffffffffffffff;
    }
    return xdVal;
}

int64_t bcnt0(uint64_t xnVal)
{
    constexpr uint64_t bitsOfUinT64 = 64;
    int64_t xdVal = 0;
    uint64_t i = 0;
    for (; i < bitsOfUinT64; i++) {
        if (((xnVal >> i) & 0x1) == 0) {
            xdVal++;
        }
    }
    return xdVal;
}

int64_t bcnt1(uint64_t xnVal)
{
    constexpr uint64_t bitsOfUinT64 = 64;
    int64_t xdVal = 0;
    uint64_t i = 0;
    for (; i < bitsOfUinT64; i++) {
        if (((xnVal >> i) & 0x1) == 1) {
            xdVal++;
        }
    }
    return xdVal;
}

int64_t clz(uint64_t xnVal)
{
    constexpr uint64_t bitsOfUinT64 = 64;
    int64_t xdVal = -1;
    int64_t i = bitsOfUinT64 - 1;
    for (; i >= 0; i--) {
        if (((xnVal >> static_cast<uint64_t>(i)) & 0x1) == 1) {
            xdVal = i;
            break;
        }
    }
    xdVal = bitsOfUinT64 - xdVal - 1;
    return xdVal;
}

int64_t sflbits(int64_t xnVal)
{
    constexpr uint64_t bitsOfUinT64 = 64;
    int64_t xdVal = 0;
    uint64_t signBit = 0;
    if (((static_cast<uint64_t>(xnVal) >> (bitsOfUinT64 - 1)) & 0x1) == 1) {
        signBit = 1;
    }
    int64_t i = 62;
    for (; i >= 0; i--) {
        if (((static_cast<uint64_t>(xnVal) >> static_cast<uint64_t>(i)) & 0x1) != signBit) {
            break;
        }
        xdVal++;
    }
    if (i == -1) {
        xdVal = 0xffffffffffffffff;
    }
    return xdVal;
}

half conv_f322f16o(float xnVal)
{
    half xdVal = xnVal;
    if (xnVal > FP16_MAX || xnVal < FP16_MIN) {
        constexpr uint64_t overFlowBits = 5;
        constexpr uint64_t convOverFlow = (1 << overFlowBits);
        SPRRegPairList sprRegPairList {{ "STATUS", convOverFlow }};
        AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);

        // +inf and -inf
        uint16_t maxValue = 0x7c00;
        half halfMaxValue = *reinterpret_cast<half*>(&maxValue);

        uint16_t minValue = 0xfc00;
        half halfMinValue = *reinterpret_cast<half*>(&minValue);
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
        uint64_t convMode = 0;
        constexpr uint64_t convModeBits = 48;
        AscendC::ModelFactory::Instance().GetSPRRegister("CTRL", &convMode);
        if (((convMode >> convModeBits) & 0x1) == 0) {
            if (xnVal > FP16_MAX) {
                xdVal = FP16_MAX;
            } else {
                xdVal = FP16_MIN;
            }
        } else {
            if (xnVal > FP16_MAX) {
                xdVal = halfMaxValue;
            } else {
                xdVal = halfMinValue;
            }
        }
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
        if (xnVal > FP16_MAX) {
            xdVal = halfMaxValue;
        } else {
            xdVal = halfMinValue;
        }
#else
        (void)halfMinValue;
        (void)halfMaxValue;
#endif
    } else if (((xnVal < FP16_UNDER) && (xnVal > 0)) || ((xnVal > -FP16_UNDER) && (xnVal < 0))) {
        constexpr uint64_t underFlowBits = 6;
        constexpr uint64_t convUnderFlow = (1 << underFlowBits);
        SPRRegPairList sprRegPairList {{ "STATUS", convUnderFlow }};
        AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);
    }
    return xdVal;
}

void ConvOverFlow(int64_t& xdVal)
{
    constexpr uint64_t overFlowBits = 5;
    constexpr uint64_t convOverFlow = (1 << overFlowBits);
    SPRRegPairList sprRegPairList{{"STATUS", convOverFlow}};
    AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);

    uint64_t convMode = 0;
    constexpr uint64_t convModeBits = 59;
    AscendC::ModelFactory::Instance().GetSPRRegister("CTRL", &convMode);
    if (((convMode >> convModeBits) & 0x1) == 0) {
        if (xdVal > S32_MAX) {
            xdVal = S32_MAX;
        } else {
            xdVal = S32_MIN;
        }
    } else {
        xdVal = S32_MIN;
    }
}

int64_t conv_f322s32a(float xnVal)
{
    int64_t xdVal = static_cast<int64_t>(xnVal);
    constexpr float roundVal = 0.5;
    if ((xdVal > S32_MAX) || (xdVal < S32_MIN)) {
        ConvOverFlow(xdVal);
    } else {
        if (xnVal - xdVal >= roundVal) {
            xdVal++;
        } else if (xdVal - xnVal >= roundVal) {
            xdVal--;
        }
    }
    return xdVal;
}

int64_t conv_f322s32c(float xnVal)
{
    int64_t xdVal = static_cast<int64_t>(xnVal);
    if ((xdVal > S32_MAX) || (xdVal < S32_MIN)) {
        ConvOverFlow(xdVal);
    } else {
        if ((xnVal - xdVal) > 0) {
            xdVal++;
        }
    }
    return xdVal;
}

int64_t conv_f322s32f(float xnVal)
{
    int64_t xdVal = static_cast<int64_t>(xnVal);
    if ((xdVal > S32_MAX) || (xdVal < S32_MIN)) {
        ConvOverFlow(xdVal);
    } else {
        if ((xnVal - xdVal) < 0) {
            xdVal--;
        }
    }
    return xdVal;
}

int64_t conv_f322s32r(float xnVal)
{
    int64_t xdVal = static_cast<int64_t>(xnVal);
    constexpr float rintVal = 0.5;
    constexpr int rintCoeff = 2;
    if ((xdVal > S32_MAX) || (xdVal < S32_MIN)) {
        ConvOverFlow(xdVal);
    } else {
        constexpr float eps = 0.000000001f;
        if (xnVal - xdVal > rintVal) {
            xdVal++;
        } else if (xdVal - xnVal > rintVal) {
            xdVal--;
        } else if ((abs(xnVal - xdVal - rintVal) < eps) || (abs(xdVal - xnVal - rintVal) < eps)) {
            if ((xdVal % rintCoeff != 0) && (xnVal > 0)) {
                xdVal++;
            } else if ((xdVal % rintCoeff != 0) && (xnVal < 0)) {
                xdVal--;
            }
        }
    }
    return xdVal;
}

void set_cond(uint64_t config)
{
    uint64_t stCond = config;
    SPRRegPairList sprRegPairList {{ "COND", stCond }};
    AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_cond();");
}

int64_t get_cond()
{
    uint64_t gtCond = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("COND", &gtCond);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_cond();");
    return static_cast<int64_t>(gtCond);
}

void set_condition_flag(uint64_t config)
{
    uint64_t stCondFlag = config;
    SPRRegPairList sprRegPairList {{ "CONDITION_FLAG", stCondFlag }};
    AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_condition_flag();");
}

int64_t get_condition_flag()
{
    uint64_t gtCondFlag = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("CONDITION_FLAG", &gtCondFlag);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_condition_flag();");
    return static_cast<int64_t>(gtCondFlag);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) ||                       \
     (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                       \
     (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 3003))
int64_t get_ctrl()
{
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 5102)|| (__NPU_ARCH__ == 3003))
    AscendC::ModelFactory::Instance().SetSubCoreId(0);
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || (__NPU_ARCH__ == 3101))
    if ASCEND_IS_AIC {
        AscendC::ModelFactory::Instance().SetSubCoreId(0);
    } else if ASCEND_IS_AIV {
        AscendC::ModelFactory::Instance().SetSubCoreId(1);
    }
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3002
    AscendC::ModelFactory::Instance().SetSubCoreId(1);
#endif
    uint64_t ctrl = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("CTRL", &ctrl);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_ctrl();");
    return static_cast<int64_t>(ctrl);
}

void set_ctrl(uint64_t sprOverflowValue)
{
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
    AscendC::ModelFactory::Instance().SetSubCoreId(0);
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || (__NPU_ARCH__ == 3101))
    if ASCEND_IS_AIC {
        AscendC::ModelFactory::Instance().SetSubCoreId(0);
    } else if ASCEND_IS_AIV {
        AscendC::ModelFactory::Instance().SetSubCoreId(1);
    }
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3002
    AscendC::ModelFactory::Instance().SetSubCoreId(1);
#endif
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetOverflowMode(sprOverflowValue);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_ctrl(%lu);", sprOverflowValue);
}
#endif

int64_t get_vms4_sr()
{
    uint64_t rsvdCnt = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("VMS4_SR", &rsvdCnt);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_vms4_sr();");
    return static_cast<int64_t>(rsvdCnt);
}

int64_t get_rsvd_cnt()
{
    uint64_t rsvdCnt = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("RSVD_CNT", &rsvdCnt);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_rsvd_cnt();");
    return static_cast<int64_t>(rsvdCnt);
}

int64_t get_ar()
{
    uint64_t arVal = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("AR", &arVal);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_ar();");
    return static_cast<int64_t>(arVal);
}

int64_t get_acc_val()
{
    uint64_t accVal = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("ACC_VAL", &accVal);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_acc_val();");
    return static_cast<int64_t>(accVal);
}

int64_t get_st_atomic_cfg()
{
    uint64_t stAtomic = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("ST_ATOMIC_CFG", &stAtomic);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_st_atomic_cfg();");
    return static_cast<int64_t>(stAtomic);
}

void set_st_atomic_cfg(uint64_t config)
{
    SPRRegPairList sprRegPairList {{ "ST_ATOMIC_CFG", config }};
    AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_st_atomic_cfg();");
}

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
void set_st_atomic_cfg(bisheng::cce::atomic_type_t type, bisheng::cce::atomic_op_t op)
{
    constexpr uint64_t atomicOpBits = 4;
    uint64_t stAtomic = ((static_cast<uint64_t>(op) << atomicOpBits) | (static_cast<uint64_t>(type)));
    SPRRegPairList sprRegPairList {{ "ST_ATOMIC_CFG", stAtomic }};
    AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "bisheng::cce::set_st_atomic_cfg();");
}
#endif

void set_st_atomic_cfg(atomic_type_t type, atomic_op_t op)
{
    constexpr uint64_t atomicOpBits = 4;
    uint64_t stAtomic = ((static_cast<uint64_t>(op) << atomicOpBits) | (static_cast<uint64_t>(type)));
    SPRRegPairList sprRegPairList {{ "ST_ATOMIC_CFG", stAtomic }};
    AscendC::ModelFactory::Instance().SetSPRRegisters(sprRegPairList);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_st_atomic_cfg();");
}

int64_t get_max_min_cnt()
{
    uint64_t maxMinCnt = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("MAX_MIN_CNT", &maxMinCnt);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_max_min_cnt();");
    return static_cast<int64_t>(maxMinCnt);
}

void get_cmpmask(__ubuf__ void* dst)
{
    uint64_t mask0 = AscendC::ModelFactory::Instance().GetCmpMaskLow();
    uint64_t mask1 = AscendC::ModelFactory::Instance().GetCmpMaskHigh();
    *(static_cast<uint64_t*>(dst)) = mask0;
    *(static_cast<uint64_t*>(dst) + 1) = mask1;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_cmpmask((__ubuf__ void* )dst=%p); [maskLow=%lu, maskHigh=%lu]", dst, mask0,
        mask1);
}

void set_cmpmask(__ubuf__ void* src)
{
    uint64_t mask0 = *(static_cast<uint64_t*>(src));
    uint64_t mask1 = *(static_cast<uint64_t*>(src) + 1);
    AscendC::ModelFactory::Instance().SetCmpMaskLow(mask0);
    AscendC::ModelFactory::Instance().SetCmpMaskHigh(mask1);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_cmpmask((__ubuf__ void* )src=%p); [maskLow=%lu, maskHigh=%lu]", src, mask0,
        mask1);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201))
void set_l1_3d_size(uint64_t boundaryValue)
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetSprL13DSize(boundaryValue);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_l1_3d_size(%lu);", boundaryValue);
}
#endif

void wait_flag(pipe_t w, pipe_t dst, event_t event)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "wait_flag(%s, %s, %d);", FormatEvent(w).c_str(), FormatEvent(dst).c_str(), event);
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201)
    ASCENDC_ASSERT((EventIDPairedChecker::GetInstance().IsValidForWaitFlag(w, dst, event)), {
        KERNEL_LOG(KERNEL_ERROR,
            "pairwise check of wait flag (src pipe: %s, dst pipe: %s, event_id: %d) failed, set flag needed first.",
            FormatEvent(w).c_str(), FormatEvent(dst).c_str(), static_cast<int32_t>(event));
    });
    EventIDPairedChecker::GetInstance().UpdateStateAfterWaitFlag(w, dst, event);
#endif
}

void set_flag(pipe_t w, pipe_t dst, event_t event)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_flag(%s, %s, %d);", FormatEvent(w).c_str(), FormatEvent(dst).c_str(), event);
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201)
    ASCENDC_ASSERT((EventIDPairedChecker::GetInstance().IsValidForSetFlag(w, dst, static_cast<event_t>(event))), {
        KERNEL_LOG(KERNEL_ERROR,
            "pairwise check of set flag (src pipe: %s, dst pipe: %s, event_id: %d) failed, an event id cannot be set "
            "twice consecutively.",
            FormatEvent(w).c_str(), FormatEvent(dst).c_str(), static_cast<int32_t>(event));
    });
    EventIDPairedChecker::GetInstance().UpdateStateAfterSetFlag(w, dst, event);
#endif
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))

void dsb(mem_dsb_t arg0)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "dsb(%u);", static_cast<uint32_t>(arg0));
}

void hwait_flag(pipe_t pipe, pipe_t tpipe, event_t event, mem_t memory, bool v)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "hwait_flag(%s, %s, %d, %u, %u);", FormatEvent(pipe).c_str(),
        FormatEvent(tpipe).c_str(), event, static_cast<uint32_t>(memory), static_cast<uint32_t>(v));
}

void hset_flag(pipe_t pipe, pipe_t tpipe, event_t event, mem_t memory, bool v)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "hset_flag(%s, %s, %d, %u, %u);", FormatEvent(pipe).c_str(),
        FormatEvent(tpipe).c_str(), event, static_cast<uint32_t>(memory), static_cast<uint32_t>(v));
}
#endif // #if __NPU_ARCH__ == 2201

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201))
void trap(uint64_t errCode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "trap(%lu);", errCode);
}
#endif // #if (__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201)

void trap()
{
    ASCENDC_ASSERT((false), {KERNEL_LOG(KERNEL_ERROR, "Aicore error exception, triggered by trap();");});
}

void set_flag(pipe_t w, pipe_t dst, uint64_t event)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_flag(%s, %s, %lu);", FormatEvent(w).c_str(), FormatEvent(dst).c_str(), event);
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201)
    ASCENDC_ASSERT((EventIDPairedChecker::GetInstance().IsValidForSetFlag(w, dst, static_cast<event_t>(event))), {
        KERNEL_LOG(KERNEL_ERROR,
            "pairwise check of set flag (src pipe: %s, dst pipe: %s, event_id: %d) failed, an event id cannot be set "
            "twice consecutively.",
            FormatEvent(w).c_str(), FormatEvent(dst).c_str(), static_cast<int32_t>(event));
    });
    EventIDPairedChecker::GetInstance().UpdateStateAfterSetFlag(w, dst, static_cast<event_t>(event));
#endif
}

void wait_flag(pipe_t w, pipe_t dst, uint64_t event)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "wait_flag(%s, %s, %lu);", FormatEvent(w).c_str(), FormatEvent(dst).c_str(), event);
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201)
    ASCENDC_ASSERT((EventIDPairedChecker::GetInstance().IsValidForWaitFlag(w, dst, static_cast<event_t>(event))), {
        KERNEL_LOG(KERNEL_ERROR,
            "pairwise check of wait flag (src pipe: %s, dst pipe: %s, event_id: %d) failed, set flag needed first.",
            FormatEvent(w).c_str(), FormatEvent(dst).c_str(), static_cast<int32_t>(event));
    });
    EventIDPairedChecker::GetInstance().UpdateStateAfterWaitFlag(w, dst, static_cast<event_t>(event));
#endif
}

void pipe_barrier(pipe_t pipe)
{
    if (pipe == PIPE_V) {
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "pipe_barrier(PIPE_V);");
    } else if (pipe == PIPE_ALL) {
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "pipe_barrier(PIPE_ALL);");
    } else if (pipe == PIPE_S) {
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "pipe_barrier(PIPE_S);");
    } else if (pipe == PIPE_M) {
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "pipe_barrier(PIPE_M);");
    } else if (pipe == PIPE_MTE1) {
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "pipe_barrier(PIPE_MTE1);");
    } else if (pipe == PIPE_MTE2) {
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "pipe_barrier(PIPE_MTE2);");
    } else if (pipe == PIPE_MTE3) {
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "pipe_barrier(PIPE_MTE3);");
    }
}

void* get_workspace(int32_t size)
{
    g_fullSizeOfWorkspace += size;
    if (g_fullSizeOfWorkspace > ONE_GIGABYTE) {
        raise(SIGABRT);
    }
    g_workspaceSharedPtr += size;
    return static_cast<void*>(g_workspaceSharedPtr - size);
}

int64_t get_block_idx()
{
    return block_idx;
}

int64_t get_block_num()
{
    return block_num;
}

void set_core_type(int idx)
{
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || (__NPU_ARCH__ == 3101))
    int cubeIdx = 0;
    int vec1Idx = 1;
    int vec2Idx = 2;
    int idxMod = idx % (g_taskRation + 1);
    if (g_kernelMode == KernelMode::MIX_MODE) {
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
        int cur_block_id = idx / (g_taskRation + 1);
        auto &ins = ConstDefiner::Instance();
        ins.cpuUB = ins.cpuUB + ins.bufferInitLen.at(Hardware::UB) * cur_block_id * g_taskRation;
        ins.hardwareCpuBufferMap[Hardware::UB] = ins.cpuUB;
        ins.cpuL1 = ins.cpuL1 + ins.bufferInitLen.at(Hardware::L1) * cur_block_id;
        ins.hardwareCpuBufferMap[Hardware::L1] = ins.cpuL1;
        uint32_t ssbufSize = 1024 * (g_taskRation + 1);
        ins.cpuSSbuf = ins.cpuSSbuf + ssbufSize * cur_block_id;
#endif
        if (idxMod == cubeIdx) {
            g_coreType = AIC_TYPE;
        } else if (idxMod == vec1Idx) {
            sub_block_idx = 0;
            g_coreType = AIV_TYPE;
        } else if (idxMod == vec2Idx) {
            sub_block_idx = 1;
            g_coreType = AIV_TYPE;
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
            ins.cpuUB = ins.cpuUB + ins.bufferInitLen.at(Hardware::UB);
            ins.hardwareCpuBufferMap[Hardware::UB] = ins.cpuUB;
#endif
        } else {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "error: g_taskRation %d\n", static_cast<int32_t>(g_taskRation));
            raise(SIGABRT);
        }
    } else if (g_kernelMode == KernelMode::AIC_MODE) {
        g_taskRation = 1;
        sub_block_idx = 0;
        g_coreType = AIC_TYPE;
    } else if (g_kernelMode == KernelMode::AIV_MODE) {
        g_taskRation = 1;
        sub_block_idx = 0;
        g_coreType = AIV_TYPE;
    }
#else
    (void)idx;
    g_coreType = 0;
    return;
#endif
}

int get_process_num()
{
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3101)
    if (g_kernelMode == KernelMode::AIC_MODE || g_kernelMode == KernelMode::AIV_MODE) {
        return block_num;
    }
    return block_num * (g_taskRation + 1);
#else
    return block_num;
#endif
}

void set_block_dim(int idx)
{
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3101)
    if (g_kernelMode == KernelMode::AIC_MODE || g_kernelMode == KernelMode::AIV_MODE) {
        block_idx = idx;
        return;
    }
    block_idx = idx / (g_taskRation + 1);
#else
    block_idx = idx;
#endif
}

int64_t get_arch_ver()
{
    uint64_t archVer = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("ARCH_VER", &archVer);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_arch_ver();");
    return static_cast<int64_t>(archVer);
}

int64_t get_pc()
{
    uint64_t pc = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("PC", &pc);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "get_pc();");
    return static_cast<int64_t>(pc);
}

void dc_preload(__gm__ uint64_t *address, int16_t offset)
{
    (void)address;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ uint64_t*)address, offset=%hd);", __func__, offset);
}

void dc_preload(__gm__ uint64_t *address, int64_t offset)
{
    (void)address;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ uint64_t*)address, offset=%ld);", __func__, offset);
}

void preload(const void *addr, int64_t prefetchLen)
{
    (void)addr;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ void*)addr, prefetchLen=%ld);", __func__, prefetchLen);
}

void preload(const void *addr)
{
    (void)addr;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ void*)addr);", __func__);
}

void icache_preload(int64_t n)
{
    (void)n;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(%ld);", __func__, n);
}

int64_t get_icache_prl_st()
{
    return 0;
}

void set_data_exp_0(uint64_t config)
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetDataExp0(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_data_exp_0(%lu);", config);
}

void set_data_exp_1(uint64_t config)
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetDataExp1(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_data_exp_1(%lu);", config);
}

void set_data_exp_2(uint64_t config)
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetDataExp2(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_data_exp_2(%lu);", config);
}

void set_data_exp_3(uint64_t config)
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetDataExp3(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_data_exp_3(%lu);", config);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3103))
void set_kernel(uint64_t kernelPara)
{
    AscendC::ModelFactory::Instance().SetKernelPara(kernelPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_kernel(%lu);", kernelPara);
}

void set_m_fmatrix(uint64_t sprFMatrix)
{
    AscendC::ModelFactory::Instance().SetSprFMatrix(sprFMatrix);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fmatrix(%lu);", sprFMatrix);
}

void set_fm_step_pos(uint64_t fmStepPosPara)
{
    AscendC::ModelFactory::Instance().SetSprFmStopPosPara(fmStepPosPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fm_step_pos(%lu);", fmStepPosPara);
}

void set_fmatrix_dual_0 (uint64_t fmDual0Para)
{
    AscendC::ModelFactory::Instance().SetSprFmDual0Para(fmDual0Para);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fmatrix_dual_0(%lu);", fmDual0Para);
}

void set_fmatrix_dual_1 (uint64_t fmDual1Para)
{
    AscendC::ModelFactory::Instance().SetSprFmDual1Para(fmDual1Para);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_fmatrix_dual_1(%lu);", fmDual1Para);
}

void set_m_padding (uint64_t padPara)
{
    AscendC::ModelFactory::Instance().SetSprPadPara(padPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_padding(%lu);", padPara);
}

void set_m_padding (half padPara)
{
    uint64_t padPara_tmp = static_cast<uint64_t>(static_cast<float>(padPara));
    AscendC::ModelFactory::Instance().SetSprPadPara(padPara_tmp);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_padding(%lu);", padPara_tmp);
}

void set_m_padding (int16_t padPara)
{
    uint64_t padPara_tmp = static_cast<uint64_t>(padPara);
    AscendC::ModelFactory::Instance().SetSprPadPara(padPara_tmp);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_padding(%lu);", padPara_tmp);
}

void set_m_padding (uint16_t padPara)
{
    uint64_t padPara_tmp = static_cast<uint64_t>(padPara);
    AscendC::ModelFactory::Instance().SetSprPadPara(padPara_tmp);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_padding(%lu);", padPara_tmp);
}

void set_m_fpc(uint64_t sprFpc)
{
    AscendC::ModelFactory::Instance().SetSprFpc(sprFpc);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_fpc(%lu);", sprFpc);
}

void set_m_quant_pre(uint64_t sprQuantPre)
{
    AscendC::ModelFactory::Instance().SetSprQuantPre(sprQuantPre);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_quant_pre(%lu);", sprQuantPre);
}

void set_m_relu_alpha(uint64_t sprReluAlpha)
{
    AscendC::ModelFactory::Instance().SetSprReluAlpha(sprReluAlpha);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_relu_alpha(%lu);", sprReluAlpha);
}

void set_m_quant_post(uint64_t sprQuantPost)
{
    AscendC::ModelFactory::Instance().SetSprQuantPost(sprQuantPost);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_quant_post(%lu);", sprQuantPost);
}

void set_m_elt_antiq_para(uint64_t sprEltAntiQuantPara)
{
    AscendC::ModelFactory::Instance().SetSprEltAntiqPara(sprEltAntiQuantPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_elt_antiq_para(%lu);", sprEltAntiQuantPara);
}

void set_m_elt_src_para(uint64_t sprEltSrcPara)
{
    AscendC::ModelFactory::Instance().SetSprEltSrcPara(sprEltSrcPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_m_elt_src_para(%lu);", sprEltSrcPara);
}

void set_cube_stride_para (uint64_t sprCubeStridePara)
{
    AscendC::ModelFactory::Instance().SetCubeStridePara(sprCubeStridePara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_cube_stride_para(%lu);", sprCubeStridePara);
}

void set_mte2_qtable0(uint64_t qTable0)
{
    AscendC::ModelFactory::Instance().SetQTable0(qTable0);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mte2_qtable0(%lu);", qTable0);
}

void set_mte2_qtable1(uint64_t qTable1)
{
    AscendC::ModelFactory::Instance().SetQTable1(qTable1);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mte2_qtable1(%lu);", qTable1);
}

void set_ktest_elt_addr(uint64_t eltAddr)
{
    AscendC::ModelFactory::Instance().SetKtestEltAddr(eltAddr);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_ktest_elt_addr(%lu);", eltAddr);
}

void set_mte2_src_para (uint64_t mte2SrcPara)
{
    AscendC::ModelFactory::Instance().SetSprMTE2_SRC_PARA(mte2SrcPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mte2_src_para(%lu);", mte2SrcPara);
}
#endif

void CheckSyncState()
{
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201)
    EventIDPairedChecker::GetInstance().IsResidualState();
    EventIDPairedChecker::GetInstance().Reset();
#endif
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
bool BufIdTracker::GetState()
{
    return g_coreType == AIV ? aivState_ : aicState_;
}

void BufIdTracker::Reset()
{
    bufIdMapAiv_.clear();
    bufIdMapAic_.clear();
    aivState_ = true;
    aicState_ = true;
}

bool BufIdTracker::AddBufIdEvent(uint8_t bufId, pipe_t pipe, bool mode, bool released)
{
    auto &state = g_coreType == AIV ? aivState_ : aicState_;
    state = UpdateState(bufId, pipe, mode, released);
    return state;
}

bool BufIdTracker::UpdateState(uint8_t bufId, pipe_t pipe, bool mode, bool released)
{
    auto &bufMap = g_coreType == AIV ? bufIdMapAiv_ : bufIdMapAic_;
    auto iter = bufMap.find(bufId);
    if (iter == bufMap.end()) {
        if (released) {
            return false;
        }
        bufMap[bufId] = {pipe, mode, released};
        return true;
    }
    auto &prevState = iter->second;
    if (released == prevState.released) {
        return false;
    }
    if (!prevState.released) {
        if (prevState.pipe != pipe || prevState.mode != mode) {
            return false;
        }
    }

    prevState = { pipe, mode, released };
    return true;
}
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_LD_DEV(INTRI, TYPE, OFFSET_TYPE)                           \
    uint64_t INTRI(TYPE *dst, OFFSET_TYPE offset)                           \
    {                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                      \
            "%s((%s)dst, (%s)offset;",                                      \
            __func__, #TYPE, #OFFSET_TYPE);                                 \
        return *(dst + offset * sizeof(TYPE));                              \
    }

REGISTER_LD_DEV(ld_dev, uint64_t, int16_t);
REGISTER_LD_DEV(ld_dev, uint32_t, int16_t);
REGISTER_LD_DEV(ld_dev, uint16_t, int16_t);
REGISTER_LD_DEV(ld_dev, uint8_t, int16_t);

#define REGISTER_ST_DEV(INTRI, TYPE, OFFSET_TYPE)                           \
    void INTRI(TYPE val, TYPE *dst, OFFSET_TYPE offset)                     \
    {                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                      \
            "%s((%s)val, (%s)dst, (%s)offset;",                             \
            __func__, #TYPE, #TYPE, #OFFSET_TYPE);                          \
        *(dst + offset * sizeof(TYPE)) = val;                               \
        return;                                                             \
    }

REGISTER_ST_DEV(st_dev, uint64_t, int16_t);
REGISTER_ST_DEV(st_dev, uint32_t, int16_t);
REGISTER_ST_DEV(st_dev, uint16_t, int16_t);
REGISTER_ST_DEV(st_dev, uint8_t, int16_t);
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
namespace bisheng {
namespace cce {
void preload(const void *addr, int64_t prefetchLen)
{
    AscendC::preload(addr, prefetchLen);
}

void preload(const void *addr)
{
    AscendC::preload(addr);
}

void dc_preload(__gm__ uint64_t *address, int16_t offset)
{
    AscendC::dc_preload(address, offset);
}

void dc_preload(__gm__ uint64_t *address, int64_t offset)
{
    AscendC::dc_preload(address, offset);
}

void ffts_cross_core_sync(pipe_t pipe, uint64_t config)
{
    AscendC::ffts_cross_core_sync(pipe, config);
}

void wait_flag_dev(int64_t flagID)
{
    AscendC::wait_flag_dev(flagID);
}

void set_fpc(uint64_t sprFpc)
{
    AscendC::set_fpc(sprFpc);
}

int64_t get_ar()
{
    return AscendC::get_ar();
}

int64_t get_arch_ver()
{
    return AscendC::get_arch_ver();
}

int64_t get_ctrl()
{
    return AscendC::get_ctrl();
}

int64_t get_icache_prl_st()
{
    return AscendC::get_icache_prl_st();
}

int64_t get_pc()
{
    return AscendC::get_pc();
}

int64_t get_st_atomic_cfg()
{
    return AscendC::get_st_atomic_cfg();
}

int64_t get_vms4_sr()
{
    return AscendC::get_vms4_sr();
}

void pipe_barrier(pipe_t pipe)
{
    AscendC::pipe_barrier(pipe);
}

uint64_t sbitset0(uint64_t x, int64_t idx)
{
    return AscendC::sbitset0(x, idx);
}

uint64_t sbitset1(uint64_t x, int64_t idx)
{
    return AscendC::sbitset1(x, idx);
}

void set_ctrl(uint64_t sprOverflowValue)
{
    AscendC::set_ctrl(sprOverflowValue);
}

void set_flag(pipe_t w, pipe_t dst, event_t event)
{
    AscendC::set_flag(w, dst, event);
}

void set_fmatrix(uint64_t sprFMatrix)
{
    AscendC::set_fmatrix(sprFMatrix);
}

void set_fmatrix_b(uint64_t sprFMatrixB)
{
    AscendC::set_fmatrix_b(sprFMatrixB);
}

void set_intra_block(pipe_t pipe, uint64_t sync_id)
{
    AscendC::set_intra_block(pipe, sync_id);
}

void set_padding(uint16_t padValue) {
    AscendC::set_padding(padValue);
}

void set_padding(int16_t padValue) {
    AscendC::set_padding(padValue);
}

void set_padding(half padValue) {
    AscendC::set_padding(padValue);
}

void set_padding(uint64_t padValue) {
    AscendC::set_padding(padValue);
}

void set_quant_pre(uint64_t sprQuantPre)
{
    AscendC::set_quant_pre(sprQuantPre);
}

void set_st_atomic_cfg(atomic_type_t type, atomic_op_t op)
{
    AscendC::set_st_atomic_cfg(type, op);
}

int64_t sff0(uint64_t xnVal)
{
    return AscendC::sff0(xnVal);
}

int64_t sff1(uint64_t xnVal)
{
    return AscendC::sff1(xnVal);
}

void trap()
{
    AscendC::trap();
}

void wait_flag(pipe_t w, pipe_t dst, uint64_t event)
{
    AscendC::wait_flag(w, dst, event);
}

void wait_intra_block(pipe_t pipe, uint64_t sync_id)
{
    AscendC::wait_intra_block(pipe, sync_id);
}
}
}
#endif
} // namespace AscendC
#endif // ASCENDC_CPU_DEBUG
