/*
 * This program is free software, you can redistribute it and/or modify it.
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This file is a part of the CANN Open Software.
 * Licensed under CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file kernel_operator_vec_transpose_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && __NPU_ARCH__ != 3102
const static int32_t TRANSPOSE_BYTE_LEN = 512;

#if defined (__NPU_ARCH__) && __NPU_ARCH__ != 3003 && __NPU_ARCH__ != 3103 && __NPU_ARCH__ != 3113
void vtranspose(__ubuf__ uint16_t* dst, __ubuf__ uint16_t* src)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = TRANSPOSE_BYTE_LEN;
    encoding::VtransposeEncoding encoding;
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, TRANSPOSE_BYTE_LEN);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, TRANSPOSE_BYTE_LEN);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, TRANSPOSE_BYTE_LEN);
}
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2002 || __NPU_ARCH__ == 3113)
template <typename T>
void V4dTransCompute(const std::string& intrName, const std::string& dataType,
    T* dst, T* src, uint16_t imageSize, uint16_t nChannel, bool conversionMode)
{
    (void)(intrName);
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstLen = imageSize * nChannel;
    uint64_t srcLen = imageSize * nChannel;
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);

    encoding::V4dTransEncoding encoding(dataType, imageSize, nChannel, conversionMode);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src, srcLen * sizeof(T));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}


#define REGISTER_VEC_V4DTRANS(INTRI, TYPE)                                                        \
    void INTRI(TYPE* dst, TYPE* src, uint16_t imageSize, uint16_t nChannel, bool conversionMode)  \
    {                                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                            \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, "                                           \
            "imageSize=%hhu, nChannel=%hhu, conversionMode=%hhu);",                               \
            __func__, #TYPE, #TYPE, imageSize, nChannel, conversionMode);                         \
        V4dTransCompute(#INTRI, #TYPE, dst, src, imageSize, nChannel, conversionMode);            \
    }

REGISTER_VEC_V4DTRANS(v4dtrans, uint8_t);
REGISTER_VEC_V4DTRANS(v4dtrans, uint16_t);
REGISTER_VEC_V4DTRANS(v4dtrans, uint32_t);
#endif

void set_va_reg_sb(ub_addr8_t addr, uint64_t* array)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    // save va ub address, TransDataTo5HD intri use it
    modelFactory.SetVARegGmAddr(static_cast<uint32_t>(addr), array);
}

void vld_va_reg(ub_addr8_t dst, __ubuf__ uint64_t *src, vpart_t config)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    // save va ub address, TransDataTo5HD intri use it
    uint64_t array[VA_REG_ARRAY_LEN];
    constexpr uint32_t higherAddr = 8;
    uint32_t offset = 0;
    if (config == vpart_t::H128) {
        offset = higherAddr;
    }

    for (int32_t i = 0; i < VA_REG_ARRAY_LEN; i++) {
        array[i] = *(src + offset + i);
    }
    modelFactory.SetVARegGmAddr(static_cast<uint32_t>(dst), array);
}

void ldva(ub_addr8_t dst, uint64_t src, bool h)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    // save va ub address, TransDataTo5HD intri use it
    uint64_t array[VA_REG_ARRAY_LEN];
    constexpr uint32_t higherAddr = 8;
    uint32_t offset = 0;
    if (h) {
        offset = higherAddr;
    }
    __ubuf__ uint64_t *srcPtr = reinterpret_cast<__ubuf__ uint64_t *>(src);
    for (int32_t i = 0; i < VA_REG_ARRAY_LEN; i++) {
        array[i] = *(srcPtr + offset + i);
    }
    modelFactory.SetVARegGmAddr(static_cast<uint32_t>(dst), array);
}

void SetOneVaReg(ModelFactory& modelFactory, uint32_t vaIndex, uint64_t baseUbAddr, uint64_t startGmAddr,
    uint64_t vaGmAddr[8])
{
    // set dst va addr,0,2,4,6 indicates the number of elements in VA register
    encoding::MoveVAEncoding encoding0(vaIndex, 0);
    encoding::MoveVAEncoding encoding2(vaIndex, 2);
    encoding::MoveVAEncoding encoding4(vaIndex, 4);
    encoding::MoveVAEncoding encoding6(vaIndex, 6);

    uint64_t vaUbAddr[VA_REG_ARRAY_LEN];
    for (int32_t i = 0; i < VA_REG_ARRAY_LEN; i++) {
        vaUbAddr[i] = baseUbAddr + vaGmAddr[i] - startGmAddr;
    }
    // set VA 0/1 element
    GPRRegPairList gprRegPairList0 {
        { static_cast<uint64_t>(encoding0.xn), vaUbAddr[0] },
        { static_cast<uint64_t>(encoding0.xm), vaUbAddr[1] },
    };
    modelFactory.SetGPRRegisters(gprRegPairList0);
    modelFactory.Run(encoding0.instrValue);

    // set VA 2/3 element
    GPRRegPairList gprRegPairList2 {
        { static_cast<uint64_t>(encoding2.xn), vaUbAddr[2] },
        { static_cast<uint64_t>(encoding2.xm), vaUbAddr[3] },
    };
    modelFactory.SetGPRRegisters(gprRegPairList2);
    modelFactory.Run(encoding2.instrValue);

    // set VA 4/5 element
    GPRRegPairList gprRegPairList4 {
        { static_cast<uint64_t>(encoding4.xn), vaUbAddr[4] },
        { static_cast<uint64_t>(encoding4.xm), vaUbAddr[5] },
    };
    modelFactory.SetGPRRegisters(gprRegPairList4);
    modelFactory.Run(encoding4.instrValue);

    // set VA 6/7 element
    GPRRegPairList gprRegPairList6 {
        { static_cast<uint64_t>(encoding6.xn), vaUbAddr[6] },
        { static_cast<uint64_t>(encoding6.xm), vaUbAddr[7] },
    };
    modelFactory.SetGPRRegisters(gprRegPairList6);
    modelFactory.Run(encoding6.instrValue);

    modelFactory.SetVARegUbAddr(vaIndex, vaUbAddr);
}

void SetVaReg(ModelFactory& modelFactory, ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride,
    uint16_t srcStride)
{
    // 1. get src/dst va address
    uint64_t vaGmAddrSrc0[VA_REG_ARRAY_LEN];
    uint64_t vaGmAddrSrc1[VA_REG_ARRAY_LEN];
    uint64_t vaGmAddrDst0[VA_REG_ARRAY_LEN];
    uint64_t vaGmAddrDst1[VA_REG_ARRAY_LEN];
    modelFactory.GetVARegGmAddr(src, vaGmAddrSrc0);
    modelFactory.GetVARegGmAddr(static_cast<uint32_t>(src) + 1, vaGmAddrSrc1);
    modelFactory.GetVARegGmAddr(dst, vaGmAddrDst0);
    modelFactory.GetVARegGmAddr(static_cast<uint32_t>(dst) + 1, vaGmAddrDst1);

    // set dst va
    uint64_t dstBaseUbAddr = 0;
    uint64_t dstStartGmAddr = vaGmAddrDst0[0];
    SetOneVaReg(modelFactory, dst, dstBaseUbAddr, dstStartGmAddr, vaGmAddrDst0);
    SetOneVaReg(modelFactory, static_cast<uint32_t>(dst) + 1, dstBaseUbAddr, dstStartGmAddr, vaGmAddrDst1);

    // set srv va
    // calc total dst length
    int32_t totalDstLen =
        vaGmAddrDst1[VA_REG_ARRAY_LEN - 1] + (repeat - 1) * dstStride * ONE_BLK_SIZE + ONE_BLK_SIZE - vaGmAddrDst0[0];
    uint64_t srcBaseUbAddr = totalDstLen;
    uint64_t srcStartGmAddr = vaGmAddrSrc0[0];
    SetOneVaReg(modelFactory, src, srcBaseUbAddr, srcStartGmAddr, vaGmAddrSrc0);
    SetOneVaReg(modelFactory, static_cast<uint32_t>(src) + 1, srcBaseUbAddr, srcStartGmAddr, vaGmAddrSrc1);
    (void)srcStride;
}

void NchwconvCompute(ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride,
    bool dstHighHalf, bool srcHighHalf, uint32_t dataType)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    // set VA
    SetVaReg(modelFactory, dst, src, repeat, dstStride, srcStride);

    encoding::VnchwconvEncoding encoding(dstStride, srcStride, repeat, static_cast<uint32_t>(dstHighHalf),
        static_cast<uint32_t>(srcHighHalf), src, dst, dataType);

    // set gpr
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    modelFactory.SetGPRRegisters(gprRegPairList);

    // set src and dst input
    // 1. get src/dst va address
    uint64_t vaGmAddrSrc0[VA_REG_ARRAY_LEN];
    uint64_t vaGmAddrSrc1[VA_REG_ARRAY_LEN];
    uint64_t vaGmAddrDst0[VA_REG_ARRAY_LEN];
    uint64_t vaGmAddrDst1[VA_REG_ARRAY_LEN];
    modelFactory.GetVARegGmAddr(src, vaGmAddrSrc0);
    modelFactory.GetVARegGmAddr(static_cast<uint32_t>(src) + 1, vaGmAddrSrc1);
    modelFactory.GetVARegGmAddr(dst, vaGmAddrDst0);
    modelFactory.GetVARegGmAddr(static_cast<uint32_t>(dst) + 1, vaGmAddrDst1);

    uint64_t vaUbAddrSrc0[VA_REG_ARRAY_LEN];
    uint64_t vaUbAddrSrc1[VA_REG_ARRAY_LEN];
    uint64_t vaUbAddrDst0[VA_REG_ARRAY_LEN];
    uint64_t vaUbAddrDst1[VA_REG_ARRAY_LEN];
    modelFactory.GetVARegUbAddr(src, vaUbAddrSrc0);
    modelFactory.GetVARegUbAddr(static_cast<uint32_t>(src) + 1, vaUbAddrSrc1);
    modelFactory.GetVARegUbAddr(dst, vaUbAddrDst0);
    modelFactory.GetVARegUbAddr(static_cast<uint32_t>(dst) + 1, vaUbAddrDst1);

    // 2. set src/dst input value
    uint64_t srcByteLen = ONE_BLK_SIZE;
    uint64_t dstByteLen = ONE_BLK_SIZE;
    for (int32_t i = 0; i < repeat; i++) {
        for (int32_t j = 0; j < VA_REG_ARRAY_LEN; j++) {
            modelFactory.SetInput(i * srcStride * ONE_BLK_SIZE + vaUbAddrSrc0[j], PVMemScope::UB,
                reinterpret_cast<void*>(i * srcStride * ONE_BLK_SIZE + vaGmAddrSrc0[j]), srcByteLen);
            modelFactory.SetInput(i * srcStride * ONE_BLK_SIZE + vaUbAddrSrc1[j], PVMemScope::UB,
                reinterpret_cast<void*>(i * srcStride * ONE_BLK_SIZE + vaGmAddrSrc1[j]), srcByteLen);
            modelFactory.SetInput(i * dstStride * ONE_BLK_SIZE + vaUbAddrDst0[j], PVMemScope::UB,
                reinterpret_cast<void*>(i * dstStride * ONE_BLK_SIZE + vaGmAddrDst0[j]), dstByteLen);
            modelFactory.SetInput(i * dstStride * ONE_BLK_SIZE + vaUbAddrDst1[j], PVMemScope::UB,
                reinterpret_cast<void*>(i * dstStride * ONE_BLK_SIZE + vaGmAddrDst1[j]), dstByteLen);
        }
    }

    // run Model
    modelFactory.Run(encoding.instrValue);

    // get output value
    for (int32_t i = 0; i < repeat; i++) {
        for (int32_t j = 0; j < VA_REG_ARRAY_LEN; j++) {
            modelFactory.GetOutput(i * dstStride * ONE_BLK_SIZE + vaUbAddrDst0[j], PVMemScope::UB,
                reinterpret_cast<void*>(i * dstStride * ONE_BLK_SIZE + vaGmAddrDst0[j]), dstByteLen);
            modelFactory.GetOutput(i * dstStride * ONE_BLK_SIZE + vaUbAddrDst1[j], PVMemScope::UB,
                reinterpret_cast<void*>(i * dstStride * ONE_BLK_SIZE + vaGmAddrDst1[j]), dstByteLen);
        }
    }
}

void scatter_vnchwconv_b32(ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride)
{
    NchwconvCompute(dst, src, repeat, dstStride, srcStride, false, false, 2);
}

void scatter_vnchwconv_b16(ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride)
{
    NchwconvCompute(dst, src, repeat, dstStride, srcStride, false, false, 1);
}

void scatter_vnchwconv_b8(ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride,
    bool dstHighHalf, bool srcHighHalf)
{
    NchwconvCompute(dst, src, repeat, dstStride, srcStride, dstHighHalf, srcHighHalf, 0);
}
#endif // __NPU_ARCH__ != 3102
} // namespace AscendC
