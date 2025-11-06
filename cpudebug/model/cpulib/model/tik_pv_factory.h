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
 * \file tik_pv_factory.h
 * \brief
 */
#ifndef ASCENDC_TIK_PV_FACTORY_H
#define ASCENDC_TIK_PV_FACTORY_H
#include "tik_pv_wrapper.h"
#include "kernel_utils.h"
#include "pv_factory_base.h"

namespace AscendC {
enum class ChipVersion {
    MINI = 0,
    LITE = 1,
    TINY = 2,
    VEC_CORE = 3,
    H200 = 4,
    CHIP_VERSIONS
};

class ModelFactory : public PvFactoryBase {
public:
    static ModelFactory& Instance()
    {
        static ModelFactory instance;
        instance.Init();
        return instance;
    }

    int32_t GetSPRRegister(const char* registerName, uint64_t* value) const override;

    int32_t SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void* src, uint64_t srcLen) const;
    int32_t Run(uint32_t instrValue) const;
    int32_t GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void* dst, uint64_t dstLen) const;

    uint64_t GetVectorExtent(uint16_t repeatTimes, uint16_t blkStride, uint16_t repStride, uint16_t blockLen,
        uint16_t blockNum = DEFAULT_BLK_NUM, bool isVpad = false) const;

    void SetSubCoreId(uint32_t subCoreId = 1) const;
    void SetUnzipSrcLen(uint32_t unzipSrcLen);
    uint32_t GetUnzipSrcLen();
    void SetSprL13DSize(uint64_t sprL13DSize);
    uint64_t GetSprL13DSize() const;

    void* deqTensor_ = nullptr;
    void* biasTensor_ = nullptr;
    half* vbiSrc0Ptr_ = nullptr;
    int32_t vbiSrc0Size_ = 0;
    uint64_t atomicDType_ = 0;

private:
    PVEnv* model_ = nullptr;
    uint64_t sprL13DSize_ = 0;

    ModelFactory();
    ~ModelFactory() override;
    void Init();
    PVEnv* GetModel();
    int32_t SetGPRRegister(uint64_t registerName, uint64_t value) const override;
    int32_t SetSPRRegister(const char* registerName, uint64_t value) const override;
    bool hasInit_ = false;
    std::vector<uint32_t> unzipSrclength_;
};
} // namespace AscendC
#endif // ASCENDC_PV_FACTORY_H
