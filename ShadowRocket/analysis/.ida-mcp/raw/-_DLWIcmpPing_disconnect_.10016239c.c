// -[DLWIcmpPing disconnect] @ 0x10016239c
void __cdecl -[DLWIcmpPing disconnect](DLWIcmpPing *self, SEL a2)
{
  ++self->stateIndex;
  if ( -[DLWIcmpPing socket](self, "socket") >= 1 )
  {
    close(-[DLWIcmpPing socket](self, "socket"));
    -[DLWIcmpPing setSocket:](self, "setSocket:", 0xFFFFFFFFLL);
  }
}
