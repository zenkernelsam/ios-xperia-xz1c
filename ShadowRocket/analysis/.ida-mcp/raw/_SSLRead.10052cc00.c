// _SSLRead @ 0x10052cc00
// attributes: thunk
OSStatus __cdecl SSLRead(SSLContextRef context, void *data, size_t dataLength, size_t *processed)
{
  return _SSLRead(context, data, dataLength, processed);
}
