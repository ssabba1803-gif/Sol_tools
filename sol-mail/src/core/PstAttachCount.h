#pragma once

// How to treat Outlook's Attachments.Count answer during PST import.
namespace pstimport {

enum class AttachCountAction {
  Skip,  // Count answered 0: the mail really has no attachments.
  Read,  // Count answered 1 or more: extract every attachment.
  Fail,  // Count could not be read: fail the mail instead of treating it
         // as "0 attachments", so it is not saved or marked as imported.
};

// `queryOk` is false when Outlook's Count query failed (COM error or a
// non-integer result). That case must never be confused with a real 0.
AttachCountAction classifyAttachCount(bool queryOk, long count);

}  // namespace pstimport
