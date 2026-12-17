// t-NES: how a file is replaced so that a power cut never leaves it half written (GPL-3.0)
// FAT cannot rename onto an existing file, so the target is removed first; the
// .tmp is complete and synced before that, and recoverTmp() finishes the job
// at the next start if the power was cut in between.
#pragma once
#include <cstdint>
#include <vector>

enum class FsOp : uint8_t { WriteTmp, Fsync, RemoveTarget, RenameTmp };
std::vector<FsOp> atomicWritePlan();

enum class TmpRecovery : uint8_t { DeleteTmp, RenameTmp };
TmpRecovery recoverTmp(bool targetExists); // what to do with a <file>.tmp found at start
