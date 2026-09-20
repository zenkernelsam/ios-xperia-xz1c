// -[GCDAsyncSocket socket_write:buffer:length:] @ 0x10021ea6c
signed __int64 __cdecl -[GCDAsyncSocket socket_write:buffer:length:](
        GCDAsyncSocket *self,
        SEL a2,
        int a3,
        const void *a4,
        unsigned __int64 a5)
{
  return write(a3, a4, a5);
}
