// -[DLWLowSocket shouldStart] @ 0x100024c2c size=0x38
bool __cdecl -[DLWLowSocket shouldStart](DLWLowSocket *self, SEL a2)
{
  if ( -[DLWLowSocket isInvalidated](self, "isInvalidated") )
    return 0;
  else
    return -[DLWLowSocket isDisconnected](self, "isDisconnected");
}