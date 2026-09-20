// _SSLWrite @ 0x10052cc90
// attributes: thunk
OSStatus __cdecl SSLWrite(SSLContextRef context, const void *data, size_t dataLength, size_t *processed)
{
  return _SSLWrite(context, data, dataLength, processed);
}
