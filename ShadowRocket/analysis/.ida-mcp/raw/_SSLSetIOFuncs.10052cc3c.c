// _SSLSetIOFuncs @ 0x10052cc3c
// attributes: thunk
OSStatus __cdecl SSLSetIOFuncs(SSLContextRef context, SSLReadFunc readFunc, SSLWriteFunc writeFunc)
{
  return _SSLSetIOFuncs(context, readFunc, writeFunc);
}
