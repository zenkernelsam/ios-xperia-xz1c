// _CFDataCreateWithBytesNoCopy @ 0x10052c7f8
// attributes: thunk
CFDataRef __cdecl CFDataCreateWithBytesNoCopy(
        CFAllocatorRef allocator,
        const UInt8 *bytes,
        CFIndex length,
        CFAllocatorRef bytesDeallocator)
{
  return _CFDataCreateWithBytesNoCopy(allocator, bytes, length, bytesDeallocator);
}
