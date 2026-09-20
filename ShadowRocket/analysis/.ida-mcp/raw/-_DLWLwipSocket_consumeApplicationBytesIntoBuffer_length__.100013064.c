// -[DLWLwipSocket consumeApplicationBytesIntoBuffer:length:] @ 0x100013064 size=0xa8
bool __cdecl -[DLWLwipSocket consumeApplicationBytesIntoBuffer:length:](
        DLWLwipSocket *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  bool result; // w0

  if ( (self->flags & 0x100) == 0 )
    return -[DLWLwipSocket consumeIncomingBytesIntoBuffer:length:](
             self,
             "consumeIncomingBytesIntoBuffer:length:",
             a3,
             a4);
  result = 0;
  if ( a3 && a4 )
  {
    if ( -[NSMutableData length](self->tlsPlainBuffer, "length") >= a4 )
    {
      memcpy(a3, -[NSMutableData bytes](self->tlsPlainBuffer, "bytes"), a4);
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        self->tlsPlainBuffer,
        "replaceBytesInRange:withBytes:length:",
        0,
        a4,
        0,
        0);
      return 1;
    }
    else
    {
      return 0;
    }
  }
  return result;
}