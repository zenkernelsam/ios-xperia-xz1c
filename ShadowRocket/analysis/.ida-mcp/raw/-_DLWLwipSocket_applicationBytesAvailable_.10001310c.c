// -[DLWLwipSocket applicationBytesAvailable] @ 0x10001310c size=0x18
unsigned __int64 __cdecl -[DLWLwipSocket applicationBytesAvailable](DLWLwipSocket *self, SEL a2)
{
  if ( (self->flags & 0x100) != 0 )
    return -[NSMutableData length](self->tlsPlainBuffer, "length");
  else
    return self->incomingBytesAvailable;
}