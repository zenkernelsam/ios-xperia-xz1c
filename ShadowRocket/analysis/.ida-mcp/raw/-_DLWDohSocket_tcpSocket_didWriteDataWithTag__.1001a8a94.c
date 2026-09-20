// -[DLWDohSocket tcpSocket:didWriteDataWithTag:] @ 0x1001a8a94 size=0x30
void __cdecl -[DLWDohSocket tcpSocket:didWriteDataWithTag:](DLWDohSocket *self, SEL a2, id a3, signed __int64 a4)
{
  int flags; // w9

  flags = self->flags;
  if ( (flags & 0x60) == 0 )
  {
    self->flags = flags | 0x40;
    objc_msgSend(a3, "readDataWithTimeout:tag:", 0, a4, -1.0);
  }
}