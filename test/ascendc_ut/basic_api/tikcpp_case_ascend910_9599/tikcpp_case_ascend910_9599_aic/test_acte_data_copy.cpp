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
#include <gtest/gtest.h>
#include "kernel_operator.h"
#include "api_check/kernel_cpu_check.h"

class TEST_TILE_DATACOPY : public testing::Test {
protected:
    void SetUp()
    {
        AscendC::SetGCoreType(1);
    }
    void TearDown()
    {
        AscendC::SetGCoreType(0);
    }
};

enum class CubeFormat {
    ND = 0,
    NZ,
    DN,
    ZN,
    ZZ,
    NN,
    ND_ALIGN,
    SCALAR,
    VECTOR,
};

template <AscendC::TPosition tpos, CubeFormat cFormat, typename TYPE> struct InputInfo {
    constexpr static AscendC::TPosition pos = tpos;
    constexpr static CubeFormat format = cFormat;
    using T = TYPE;
};

int32_t constexpr GetNdNzMask(CubeFormat dstFormat, CubeFormat srcFormat)
{
    if ((srcFormat == CubeFormat::ND) && (dstFormat == CubeFormat::NZ)) {
        return 1;
    } else if ((srcFormat == CubeFormat::NZ) && (dstFormat == CubeFormat::ND)) {
        return 2;
    }
    return 0;
}

template <class A_TYPE, class B_TYPE, class C_TYPE, class L0C_TYPE, class BIAS_TYPE, bool HAS_BIAS> class E2eCase {
    using SrcT = typename A_TYPE::T;
    using Src1T = typename B_TYPE::T;
    using DstT = typename C_TYPE::T;
    using BiasT = typename BIAS_TYPE::T;
    using L0cT = typename L0C_TYPE::T;

public:
    __aicore__ inline E2eCase() {}
    __aicore__ inline void Init(AscendC::TPipe *tpipe, int32_t m, int32_t n, int32_t k)
    {
        pipe = tpipe;
        mLength = m;
        nLength = n;
        kLength = k;

        pipe->InitBuffer(qidA1_, 1, mLength * kLength * sizeof(SrcT));
        pipe->InitBuffer(qidB1_, 1, nLength * kLength * sizeof(Src1T));

        pipe->InitBuffer(qidA2_, 1, mLength * kLength * sizeof(SrcT));
        pipe->InitBuffer(qidB2_, 1, nLength * kLength * sizeof(Src1T));

        if constexpr (HAS_BIAS) {
            pipe->InitBuffer(inQueueC1, 1, nLength * sizeof(BiasT));
            pipe->InitBuffer(outQueueC2, 1, nLength * sizeof(L0cT));
        }

        pipe->InitBuffer(qidCO1_, 1, mLength * nLength * sizeof(L0cT));
    }
    __aicore__ inline void SetTensorA(const AscendC::GlobalTensor<SrcT> &gm)
    {
        aGlobal_ = gm;
    }
    __aicore__ inline void SetTensorB(const AscendC::GlobalTensor<Src1T> &gm)
    {
        bGlobal_ = gm;
    }
    __aicore__ inline void SetBias(const AscendC::GlobalTensor<BiasT> &biasGlobal)
    {
        biasGlobal_ = biasGlobal;
    }

    __aicore__ inline void CopyGmToA1Nd2Nz()
    {
        AscendC::LocalTensor<SrcT> leftMatrix = qidA1_.template AllocTensor<SrcT>();

        auto srcLayout = AscendC::MakeRowMajorLayout<SrcT>(mLength, kLength);
        auto dstLayout = AscendC::MakeNZLayout<SrcT>(mLength, kLength);

        auto srcTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::GM>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::A1>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);

        AscendC::GlobalTensor<srcTraitType> aGlobalTrait;
        aGlobalTrait.SetTensorTrait(srcTrait);
        aGlobalTrait.address_ = aGlobal_.address_;
        aGlobalTrait.oriAddress_ = aGlobal_.oriAddress_;
        aGlobalTrait.bufferSize_ = aGlobal_.bufferSize_;
        aGlobalTrait.cacheMode_ = aGlobal_.cacheMode_;

        AscendC::LocalTensor<dstTraitType> leftMatrixTrait;
        leftMatrixTrait.SetTensorTrait(dstTrait);
        leftMatrixTrait.SetAddr(leftMatrix.address_);

        AscendC::DataCopy(leftMatrixTrait, aGlobalTrait);

        qidA1_.EnQue(leftMatrix);
    }

    __aicore__ inline void CopyGmToB1Nd2Nz()
    {
        AscendC::LocalTensor<Src1T> rightMatrix = qidB1_.template AllocTensor<Src1T>();

        auto srcLayout = AscendC::MakeRowMajorLayout<SrcT>(kLength, nLength);
        auto dstLayout = AscendC::MakeNZLayout<SrcT>(kLength, nLength);

        auto srcTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::GM>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::B1>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);

        AscendC::GlobalTensor<srcTraitType> bGlobalTrait;
        bGlobalTrait.SetTensorTrait(srcTrait);
        bGlobalTrait.address_ = bGlobal_.address_;
        bGlobalTrait.oriAddress_ = bGlobal_.oriAddress_;
        bGlobalTrait.bufferSize_ = bGlobal_.bufferSize_;
        bGlobalTrait.cacheMode_ = bGlobal_.cacheMode_;

        AscendC::LocalTensor<dstTraitType> rightMatrixTrait;
        rightMatrixTrait.SetTensorTrait(dstTrait);
        rightMatrixTrait.SetAddr(rightMatrix.address_);

        AscendC::DataCopy(rightMatrixTrait, bGlobalTrait);

        qidB1_.EnQue(rightMatrix);
    }

    __aicore__ inline void CopyGmToA1()
    {
        AscendC::LocalTensor<SrcT> leftMatrix = qidA1_.template AllocTensor<SrcT>();

        auto srcLayout = AscendC::MakeNZLayout<SrcT>(mLength, kLength);
        auto dstLayout = AscendC::MakeNZLayout<SrcT>(mLength, kLength);

        auto srcTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::GM>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::A1>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);

        AscendC::GlobalTensor<srcTraitType> aGlobalTrait;
        aGlobalTrait.SetTensorTrait(srcTrait);
        aGlobalTrait.address_ = aGlobal_.address_;
        aGlobalTrait.oriAddress_ = aGlobal_.oriAddress_;
        aGlobalTrait.bufferSize_ = aGlobal_.bufferSize_;
        aGlobalTrait.cacheMode_ = aGlobal_.cacheMode_;

        AscendC::LocalTensor<dstTraitType> leftMatrixTrait;
        leftMatrixTrait.SetTensorTrait(dstTrait);
        leftMatrixTrait.SetAddr(leftMatrix.address_);

        AscendC::DataCopy(leftMatrixTrait, aGlobalTrait);

        qidA1_.EnQue(leftMatrix);
    }

    __aicore__ inline void CopyGmToB1()
    {
        AscendC::LocalTensor<Src1T> rightMatrix = qidB1_.template AllocTensor<Src1T>();

        auto srcLayout = AscendC::MakeNZLayout<SrcT>(kLength, nLength);
        auto dstLayout = AscendC::MakeNZLayout<SrcT>(kLength, nLength);

        auto srcTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::GM>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::A1>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);

        AscendC::GlobalTensor<srcTraitType> bGlobalTrait;
        bGlobalTrait.SetTensorTrait(srcTrait);
        bGlobalTrait.address_ = aGlobal_.address_;
        bGlobalTrait.oriAddress_ = aGlobal_.oriAddress_;
        bGlobalTrait.bufferSize_ = aGlobal_.bufferSize_;
        bGlobalTrait.cacheMode_ = aGlobal_.cacheMode_;

        AscendC::LocalTensor<dstTraitType> rightMatrixTrait;
        rightMatrixTrait.SetTensorTrait(dstTrait);
        rightMatrixTrait.SetAddr(rightMatrix.address_);

        AscendC::DataCopy(rightMatrixTrait, bGlobalTrait);

        qidB1_.EnQue(rightMatrix);
    }

    __aicore__ inline void Compute()
    {
        AscendC::MmadParams mmadParams;
        mmadParams.m = mLength;
        mmadParams.n = nLength;
        mmadParams.k = kLength;
        mmadParams.isBias = HAS_BIAS;

        auto co1Local = qidCO1_.AllocTensor<L0cT>();
        auto a2 = qidA2_.DeQue<SrcT>();
        auto b2 = qidB2_.DeQue<Src1T>();
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::Mmad(co1Local, a2, b2, mmadParams);

        qidA2_.FreeTensor(a2);
        qidB2_.FreeTensor(b2);
        qidCO1_.EnQue(co1Local);
    }

    __aicore__ inline void CopyL0CToGm(const AscendC::GlobalTensor<DstT> &gm)
    {
        if constexpr (C_TYPE::format ==  CubeFormat::NZ) {
            auto l0cLayout = AscendC::MakeNZLayout<AscendC::Std::ignore_t>(mLength, nLength);
            auto dstLayout = AscendC::MakeNZLayout<AscendC::Std::ignore_t>(mLength, nLength);

            auto l0cTrait = AscendC::MakeTensorTrait<L0cT, AscendC::TPosition::CO1>(l0cLayout);
            auto dstTrait = AscendC::MakeTensorTrait<DstT, AscendC::TPosition::GM>(dstLayout);

            using l0cTraitType = decltype(l0cTrait);
            using dstTraitType = decltype(dstTrait);
        
            AscendC::LocalTensor<l0cTraitType> l0cLocal = qidCO1_.DeQue<l0cTraitType>();
            l0cLocal.SetTensorTrait(l0cTrait);

            AscendC::GlobalTensor<dstTraitType> dstGlobal;
            dstGlobal.SetTensorTrait(dstTrait);
            dstGlobal.address_ = gm.address_;
            dstGlobal.oriAddress_ = gm.oriAddress_;
            dstGlobal.bufferSize_ = gm.bufferSize_;

            AscendC::Fixpipe(dstGlobal, l0cLocal);
            qidCO1_.FreeTensor(l0cLocal);
        } else if constexpr (C_TYPE::format ==  CubeFormat::ND) {
            auto l0cLayout = AscendC::MakeNZLayout<AscendC::Std::ignore_t>(mLength, nLength);
            auto dstLayout = AscendC::MakeRowMajorLayout<DstT>(mLength, nLength);

            auto l0cTrait = AscendC::MakeTensorTrait<L0cT, AscendC::TPosition::CO1>(l0cLayout);
            auto dstTrait = AscendC::MakeTensorTrait<DstT, AscendC::TPosition::GM>(dstLayout);

            using l0cTraitType = decltype(l0cTrait);
            using dstTraitType = decltype(dstTrait);
        
            AscendC::LocalTensor<l0cTraitType> l0cLocal = qidCO1_.DeQue<l0cTraitType>();
            l0cLocal.SetTensorTrait(l0cTrait);

            AscendC::GlobalTensor<dstTraitType> dstGlobal;
            dstGlobal.SetTensorTrait(dstTrait);
            dstGlobal.address_ = gm.address_;
            dstGlobal.oriAddress_ = gm.oriAddress_;
            dstGlobal.bufferSize_ = gm.bufferSize_;
            AscendC::Fixpipe(dstGlobal, l0cLocal);
            qidCO1_.FreeTensor(l0cLocal);
        } else if constexpr (C_TYPE::format ==  CubeFormat::DN) {
            auto l0cLayout = AscendC::MakeNZLayout<AscendC::Std::ignore_t>(mLength, nLength);
            auto dstLayout = AscendC::MakeColumnMajorLayout<DstT>(mLength, nLength);

            auto l0cTrait = AscendC::MakeTensorTrait<L0cT, AscendC::TPosition::CO1>(l0cLayout);
            auto dstTrait = AscendC::MakeTensorTrait<DstT, AscendC::TPosition::GM>(dstLayout);

            using l0cTraitType = decltype(l0cTrait);
            using dstTraitType = decltype(dstTrait);
        
            AscendC::LocalTensor<l0cTraitType> l0cLocal = qidCO1_.DeQue<l0cTraitType>();
            l0cLocal.SetTensorTrait(l0cTrait);

            AscendC::GlobalTensor<dstTraitType> dstGlobal;
            dstGlobal.SetTensorTrait(dstTrait);
            dstGlobal.address_ = gm.address_;
            dstGlobal.oriAddress_ = gm.oriAddress_;
            dstGlobal.bufferSize_ = gm.bufferSize_;
            AscendC::Fixpipe(dstGlobal, l0cLocal);
            qidCO1_.FreeTensor(l0cLocal);
        }
    }

    __aicore__ inline void CopyInBias()
    {
        AscendC::LocalTensor<BiasT> bias1Local = inQueueC1.AllocTensor<BiasT>();

        auto srcLayout = AscendC::MakeRowMajorLayout<BiasT>(1, nLength);
        auto dstLayout = AscendC::MakeRowMajorLayout<BiasT>(1, nLength);

        auto srcTrait = AscendC::MakeTensorTrait<BiasT, AscendC::TPosition::GM>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<BiasT, AscendC::TPosition::C1>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);

        AscendC::GlobalTensor<srcTraitType> biasGlobalTrait;
        biasGlobalTrait.SetTensorTrait(srcTrait);
        biasGlobalTrait.address_ = biasGlobal_.address_;
        biasGlobalTrait.oriAddress_ = biasGlobal_.oriAddress_;
        biasGlobalTrait.bufferSize_ = biasGlobal_.bufferSize_;
        biasGlobalTrait.cacheMode_ = biasGlobal_.cacheMode_;

        AscendC::LocalTensor<dstTraitType> bias1LocalTrait;
        bias1LocalTrait.SetTensorTrait(dstTrait);
        bias1LocalTrait.SetAddr(bias1Local.address_);

        AscendC::DataCopy(bias1LocalTrait, biasGlobalTrait);

        inQueueC1.EnQue(bias1Local);
    }

    __aicore__ inline void SplitBias()
    {
        AscendC::LocalTensor<BiasT> bias1Local = inQueueC1.DeQue<BiasT>();
        AscendC::LocalTensor<L0cT> bias2Local = outQueueC2.AllocTensor<L0cT>();

        auto srcLayout = AscendC::MakeRowMajorLayout<BiasT>(1, nLength);
        auto dstLayout = AscendC::MakeRowMajorLayout<L0cT>(1, nLength);

        auto srcTrait = AscendC::MakeTensorTrait<BiasT, AscendC::TPosition::C1>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<L0cT, AscendC::TPosition::C2>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);

        AscendC::LocalTensor<srcTraitType> bias1LocalTrait;
        bias1LocalTrait.SetTensorTrait(srcTrait);
        bias1LocalTrait.SetAddr(bias1Local.address_);

        AscendC::LocalTensor<dstTraitType> bias2LocalTrait;
        bias2LocalTrait.SetTensorTrait(dstTrait);
        bias2LocalTrait.SetAddr(bias2Local.address_);

        AscendC::DataCopy(bias2LocalTrait, bias1LocalTrait);

        outQueueC2.EnQue<L0cT>(bias2Local);
        inQueueC1.FreeTensor(bias1Local);
    }

    __aicore__ inline void ComputeBt()
    {
        AscendC::MmadParams mmadParams;
        mmadParams.m = mLength;
        mmadParams.n = nLength;
        mmadParams.k = kLength;
        mmadParams.isBias = HAS_BIAS;

        auto co1Local = qidCO1_.AllocTensor<L0cT>();
        auto a2 = qidA2_.DeQue<SrcT>();
        auto b2 = qidB2_.DeQue<Src1T>();
        auto bias2Local = outQueueC2.DeQue<L0cT>();
        AscendC::PipeBarrier<PIPE_ALL>();

        AscendC::Mmad(co1Local, a2, b2, bias2Local, mmadParams);

        qidA2_.FreeTensor(a2);
        qidB2_.FreeTensor(b2);
        qidCO1_.EnQue(co1Local);
        outQueueC2.FreeTensor(bias2Local);
    }

    __aicore__ inline void Load2DA1ToL0A()
    {
        auto srcLayout = AscendC::MakeNZLayout<SrcT>(mLength, kLength);
        auto dstLayout = AscendC::MakeNZLayout<SrcT>(mLength, kLength);

        auto srcTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::A1>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<SrcT, AscendC::TPosition::A2>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);
        
        auto a1Matrix = qidA1_.template DeQue<srcTraitType>();
        a1Matrix.SetTensorTrait(srcTrait);
        AscendC::LocalTensor<SrcT> a2 = qidA2_.AllocTensor<SrcT>();
        AscendC::LocalTensor<dstTraitType> a2Matrix;
        a2Matrix.SetTensorTrait(dstTrait);
        a2Matrix.SetAddr(a2.address_);
        AscendC::LoadData(a2Matrix, a1Matrix);
      
        qidA2_.EnQue(a2Matrix);
        qidA1_.FreeTensor(a1Matrix);
    }

    __aicore__ inline void Load2DA1ToL0B()
    {
        auto srcLayout = AscendC::MakeNZLayout<Src1T>(kLength, nLength);
        auto shape = AscendC::MakeShape(AscendC::MakeShape(AscendC::Std::Int<AscendC::TileInternal::C0_SIZE / sizeof(Src1T)>{}, kLength / (AscendC::TileInternal::C0_SIZE / sizeof(Src1T))),
            AscendC::MakeShape(AscendC::Std::Int<AscendC::TileInternal::FRACTAL_FIXED>{}, nLength / AscendC::TileInternal::FRACTAL_FIXED));
        auto stride = AscendC::MakeStride(AscendC::MakeStride(AscendC::Std::Int<1>{}, AscendC::TileInternal::C0_SIZE / sizeof(Src1T) * nLength),
            AscendC::MakeStride(AscendC::Std::Int<AscendC::TileInternal::C0_SIZE / sizeof(Src1T)>{}, AscendC::Std::Int<AscendC::TileInternal::C0_SIZE / sizeof(Src1T) * AscendC::TileInternal::FRACTAL_FIXED>{}));
        auto dstLayout = AscendC::MakeLayout(shape, stride);

        auto srcTrait = AscendC::MakeTensorTrait<Src1T, AscendC::TPosition::B1>(srcLayout);
        auto dstTrait = AscendC::MakeTensorTrait<Src1T, AscendC::TPosition::B2>(dstLayout);

        using srcTraitType = decltype(srcTrait);
        using dstTraitType = decltype(dstTrait);
        
        auto b1Matrix = qidB1_.template DeQue<srcTraitType>();
        b1Matrix.SetTensorTrait(srcTrait);
        AscendC::LocalTensor<Src1T> b2 = qidB2_.AllocTensor<Src1T>();
        AscendC::LocalTensor<dstTraitType> b2Matrix;
        b2Matrix.SetTensorTrait(dstTrait);
        b2Matrix.SetAddr(b2.address_);
        AscendC::LoadData(b2Matrix, b1Matrix);
      
        qidB2_.EnQue(b2Matrix);
        qidB1_.FreeTensor(b1Matrix);
    }

    __aicore__ inline void IterateAll(const AscendC::GlobalTensor<DstT> &gm)
    {
        if (A_TYPE::format == CubeFormat::ND) {
            CopyGmToA1Nd2Nz();
            CopyGmToB1Nd2Nz();
        } else if (A_TYPE::format == CubeFormat::NZ) {
            // gm ->l1(nz->nz), l1 ->loa/lob(with transpose)
            CopyGmToA1();
            CopyGmToB1();
        }

        Load2DA1ToL0A();
        Load2DA1ToL0B();

        if constexpr(HAS_BIAS) {
            CopyInBias();
            SplitBias();
            ComputeBt();
        } else {
            Compute();
        }

        CopyL0CToGm(gm);
    }

private:
    AscendC::TPipe *pipe = nullptr;
    int32_t mLength = 0;
    int32_t nLength = 0;
    int32_t kLength = 0;

    AscendC::TQue<AscendC::TPosition::A1, 1, GetNdNzMask(CubeFormat::NZ, A_TYPE::format)> qidA1_;
    AscendC::TQue<AscendC::TPosition::B1, 1, GetNdNzMask(CubeFormat::NZ, B_TYPE::format)> qidB1_;
    AscendC::TQue<AscendC::TPosition::A2, 1> qidA2_;
    AscendC::TQue<AscendC::TPosition::B2, 1> qidB2_;
    AscendC::TQue<AscendC::TPosition::CO1, 1> qidCO1_;
    AscendC::TQue<AscendC::TPosition::C1, 1> inQueueC1;
    AscendC::TQue<AscendC::TPosition::C2, 1> outQueueC2;

    AscendC::LocalTensor<SrcT> leftMatrix_;
    AscendC::LocalTensor<Src1T> rightMatrix_;
    AscendC::LocalTensor<BiasT> inputBias_;
    AscendC::GlobalTensor<SrcT> aGlobal_;
    AscendC::GlobalTensor<Src1T> bGlobal_;
    AscendC::GlobalTensor<BiasT> biasGlobal_;
};

template <class A_TYPE, class B_TYPE, class L0CType, class C_TYPE, class BIAS_TYPE, bool HAS_BIAS>
__aicore__ inline void E2eKernel(GM_ADDR aGM, GM_ADDR bGM, GM_ADDR cGM, GM_ADDR biasGM, int32_t m, int32_t n, int32_t k, int32_t usedCoreNum)
{
    // cube core cases, ignore vector core
    if (g_coreType == AscendC::AIV) {
        return;
    }

    if (AscendC::GetBlockIdx() >= usedCoreNum) {
        return;
    }

    using A_T = typename A_TYPE::T;
    using B_T = typename B_TYPE::T;
    using L0C_T = typename L0CType::T;
    using C_T = typename C_TYPE::T;
    using BiasT = typename BIAS_TYPE::T;

    AscendC::GlobalTensor<A_T> aGlobal;
    AscendC::GlobalTensor<B_T> bGlobal;
    AscendC::GlobalTensor<C_T> cGlobal;
    AscendC::GlobalTensor<BiasT> biasGlobal;

    aGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ A_T *>(aGM), m * k);
    bGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ B_T *>(bGM), k * n);
    cGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ C_T *>(cGM), m * n);
    biasGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ BiasT *>(biasGM), n);

    AscendC::InitSocState();

    AscendC::TPipe que;
    E2eCase<A_TYPE, B_TYPE, L0CType, C_TYPE, BIAS_TYPE, HAS_BIAS> ins;
    ins.Init(&que, m, n, k);

    ins.SetTensorA(aGlobal);
    ins.SetTensorB(bGlobal);
    ins.SetBias(biasGlobal);
    ins.IterateAll(cGlobal);
}

#define KERNEL_TILE_E2E(coreNum, M, N, K, A_Pos, B_Pos, C_Pos, BIAS_Pos, A_Format, B_Format, C_Format, BIAS_Format, A_DType, B_DType, C_DType, BIAS_DType, HAS_BIAS) \
    TEST_F(TEST_TILE_DATACOPY, kernel_tile_datacopy_##coreNum##_##M##_##N##_##K##_##A_Pos##_##B_Pos##_##C_Pos##_##BIAS_Pos##_##A_Format##_##B_Format##_##C_Format##_##BIAS_Format##_##A_DType##_##B_DType##_##C_DType##_##BIAS_DType##_##HAS_BIAS) \
    { \
        uint8_t aGM[M * K * sizeof(A_DType)] = {0}; \
        uint8_t bGM[K * M * sizeof(B_DType)] = {0}; \
        uint8_t cGM[M * N * sizeof(C_DType)] = {0}; \
        uint8_t biasGM[N * sizeof(BIAS_DType)] = {0}; \
        using aType = InputInfo<AscendC::TPosition::A_Pos, CubeFormat::A_Format, A_DType>; \
        using bType = InputInfo<AscendC::TPosition::B_Pos, CubeFormat::B_Format, B_DType>; \
        using l0cType = InputInfo<AscendC::TPosition::CO1, CubeFormat::C_Format, C_DType>; \
        using cType = InputInfo<AscendC::TPosition::C_Pos, CubeFormat::C_Format, C_DType>; \
        using biasType = InputInfo<AscendC::TPosition::BIAS_Pos, CubeFormat::BIAS_Format, BIAS_DType>; \
        E2eKernel<aType, bType, l0cType, cType, biasType, HAS_BIAS>(aGM, bGM, cGM, biasGM, M, N, K, coreNum); \
        for (uint32_t i = 0; i < M * N; i++) { \
            EXPECT_EQ(cGM[i], 0x00); \
        } \
    }

KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, ND, ND, DN, ND, bfloat16_t, bfloat16_t, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, ND, ND, ND, ND, bfloat16_t, bfloat16_t, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, NZ, NZ, NZ, ND, bfloat16_t, bfloat16_t, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, ND, ND, DN, ND, half, half, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, ND, ND, ND, ND, half, half, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, NZ, NZ, NZ, ND, half, half, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, ND, ND, ND, ND, float, float, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 16, GM, GM, GM, GM, ND, ND, DN, ND, float, float, float, float, 1)
KERNEL_TILE_E2E(1, 16, 32, 32, GM, GM, GM, GM, ND, ND, ND, ND, int8_t, int8_t, int32_t, int32_t, 1) // LOAD L1 TO L0B 3Dv2 not support
KERNEL_TILE_E2E(1, 128, 64, 128, GM, GM, GM, GM, ND, ND, ND, ND, half, half, float, float, 1)
KERNEL_TILE_E2E(1, 16, 16, 32, GM, GM, GM, GM, ND, ND, ND, ND, half, half, float, float, 1)
KERNEL_TILE_E2E(1, 128, 64, 128, GM, GM, GM, GM, ND, ND, ND, ND, float, float, float, float, 1)
KERNEL_TILE_E2E(1, 128, 128, 128, GM, GM, GM, GM, ND, ND, ND, ND, int8_t, int8_t, int32_t, int32_t, 1)
KERNEL_TILE_E2E(1, 32, 64, 64, GM, GM, GM, GM, ND, ND, ND, ND, int8_t, int8_t, int32_t, int32_t, 1)