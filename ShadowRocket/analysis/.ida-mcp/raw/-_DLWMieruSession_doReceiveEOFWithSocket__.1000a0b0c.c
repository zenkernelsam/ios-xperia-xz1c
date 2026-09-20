// -[DLWMieruSession doReceiveEOFWithSocket:] @ 0x1000a0b0c size=0x3c
void __cdecl -[DLWMieruSession doReceiveEOFWithSocket:](DLWMieruSession *self, SEL a2, id a3)
{
  if ( !-[DLWMieruSession closed](self, "closed", a3) )
    -[DLWMieruSession closeWithReason:](self, "closeWithReason:", CFSTR("mieru udp receive eof"));
}