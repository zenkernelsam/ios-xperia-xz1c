// -[GCDAsyncSocketPreBuffer getReadBuffer:availableBytes:] @ 0x100221f50
void __cdecl -[GCDAsyncSocketPreBuffer getReadBuffer:availableBytes:](
        GCDAsyncSocketPreBuffer *self,
        SEL a2,
        char **a3,
        unsigned __int64 *a4)
{
  if ( a3 )
    *a3 = self->readPointer;
  if ( a4 )
    *a4 = -[GCDAsyncSocketPreBuffer availableBytes](self, "availableBytes");
}
