// _CFWriteStreamSetClient @ 0x10052ca8c
// attributes: thunk
Boolean __cdecl CFWriteStreamSetClient(
        CFWriteStreamRef stream,
        CFOptionFlags streamEvents,
        CFWriteStreamClientCallBack clientCB,
        CFStreamClientContext *clientContext)
{
  return _CFWriteStreamSetClient(stream, streamEvents, clientCB, clientContext);
}
