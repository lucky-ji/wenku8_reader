// SPDX-License-Identifier: LicenseRef-MITNC-1.0
#pragma once
#include "Wenku8Sdk.h"
namespace Wenku8::Detail
{
    void downloadTextPackage(int, const std::filesystem::path&, CachePolicy, HttpTransport&,
                             const TransferOptions&, FileCache*, std::chrono::seconds);
}
