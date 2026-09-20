// _CFStringTokenizerGetCurrentTokenRange @ 0x10052ca50
// attributes: thunk
CFRange __cdecl CFStringTokenizerGetCurrentTokenRange(CFStringTokenizerRef tokenizer)
{
  CFRange CurrentTokenRange; // kr00_16
  CFRange result; // 0:x0.16

  CurrentTokenRange = _CFStringTokenizerGetCurrentTokenRange(tokenizer);
  result.length = CurrentTokenRange.length;
  result.location = CurrentTokenRange.location;
  return result;
}
