// _CFStringCreateWithBytesNoCopy @ 0x10052c9cc
// attributes: thunk
CFStringRef __cdecl CFStringCreateWithBytesNoCopy(
        CFAllocatorRef alloc,
        const UInt8 *bytes,
        CFIndex numBytes,
        CFStringEncoding encoding,
        Boolean isExternalRepresentation,
        CFAllocatorRef contentsDeallocator)
{
  return _CFStringCreateWithBytesNoCopy(alloc, bytes, numBytes, encoding, isExternalRepresentation, contentsDeallocator);
}
