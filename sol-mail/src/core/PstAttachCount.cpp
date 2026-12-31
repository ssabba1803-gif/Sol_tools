#include "core/PstAttachCount.h"

namespace pstimport {

AttachCountAction classifyAttachCount(bool queryOk, long count) {
  if (!queryOk || count < 0) {
    return AttachCountAction::Fail;
  }
  if (count == 0) {
    return AttachCountAction::Skip;
  }
  return AttachCountAction::Read;
}

}  // namespace pstimport
