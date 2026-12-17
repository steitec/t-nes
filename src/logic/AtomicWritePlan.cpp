// t-NES: atomic file replacement (GPL-3.0)
#include "AtomicWritePlan.h"

std::vector<FsOp> atomicWritePlan() {
  return {FsOp::WriteTmp, FsOp::Fsync, FsOp::RemoveTarget, FsOp::RenameTmp};
}

TmpRecovery recoverTmp(bool targetExists) {
  return targetExists ? TmpRecovery::DeleteTmp : TmpRecovery::RenameTmp;
}
