// _CFStringGetBytes @ 0x10052c9e4
// attributes: thunk
CFIndex __cdecl CFStringGetBytes(
        CFStringRef theString,
        CFRange range,
        CFStringEncoding encoding,
        UInt8 lossByte,
        Boolean isExternalRepresentation,
        UInt8 *buffer,
        CFIndex maxBufLen,
        CFIndex *usedBufLen)
{
  return _CFStringGetBytes(
           theString,
           range,
           encoding,
           lossByte,
           isExternalRepresentation,
           buffer,
           maxBufLen,
           usedBufLen);
}
