// -[DLWLwipSocket sslReadWithBuffer:length:] @ 0x100014984
int __cdecl -[DLWLwipSocket sslReadWithBuffer:length:](DLWLwipSocket *self, SEL a2, void *a3, unsigned __int64 *a4)
{
  unsigned __int64 incomingBytesAvailable; // x9
  unsigned __int64 v6; // x20
  unsigned int v7; // w0
  unsigned __int64 v8; // x8
  int result; // w0

  if ( !a4 )
    return -9803;
  if ( !*a4 )
    return -9803;
  incomingBytesAvailable = self->incomingBytesAvailable;
  if ( incomingBytesAvailable )
  {
    if ( *a4 >= incomingBytesAvailable )
      v6 = self->incomingBytesAvailable;
    else
      v6 = *a4;
    v7 = -[DLWLwipSocket consumeIncomingBytesIntoBuffer:length:](self, "consumeIncomingBytesIntoBuffer:length:", a3, v6);
    if ( v7 )
      v8 = v6;
    else
      v8 = 0;
    if ( v7 )
      result = 0;
    else
      result = -9803;
    goto LABEL_17;
  }
  if ( (self->flags & 0x10) == 0 )
  {
    v8 = 0;
    result = -9803;
LABEL_17:
    *a4 = v8;
    return result;
  }
  return -9805;
}
