// -[GCDAsyncSocket socket_writev:iovec:iovcnt:] @ 0x10021ea7c
signed __int64 __cdecl -[GCDAsyncSocket socket_writev:iovec:iovcnt:](
        GCDAsyncSocket *self,
        SEL a2,
        int a3,
        const iovec *a4,
        int a5)
{
  return writev(a3, a4, a5);
}
