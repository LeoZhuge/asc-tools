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
 * \file npucheck_common.h
 * \brief
 */
#ifndef ASCENDC_NPUCHK_COMMON_H
#define ASCENDC_NPUCHK_COMMON_H

#include <cstdint>
#include <map>
#include <sstream>
#include "npuchk.h"

namespace npuchk {
void GetBackTrace(std::ostringstream &traceString);
MemChkPos CheckMemPosition(uint64_t addr, uint32_t len, uint64_t addrGd, uint32_t lenGd);
ThardwareT GetPhyType(TbufPosT pos);
void NpuCheckErrorMsgProcess(
    std::string errorNum, std::ostringstream &errorDesc, bool showtTrace = true, bool throwExp = true);
}
#endif