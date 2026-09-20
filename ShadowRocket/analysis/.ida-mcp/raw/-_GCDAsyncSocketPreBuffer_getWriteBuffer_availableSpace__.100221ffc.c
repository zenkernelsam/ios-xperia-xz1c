// -[GCDAsyncSocketPreBuffer getWriteBuffer:availableSpace:] @ 0x100221ffc
void __cdecl -[GCDAsyncSocketPreBuffer getWriteBuffer:availableSpace:](
        GCDAsyncSocketPreBuffer *self,
        SEL a2,
        char **a3,
        unsigned __int64 *a4)
{
  if ( a3 )
    *a3 = self->writePointer;
  if ( a4 )
    *a4 = -[GCDAsyncSocketPreBuffer availableSpace](self, "availableSpace");
}
