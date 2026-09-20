// -[DLWLowSocket lwipContext:outputPacket:] @ 0x100024cb4 size=0x54
void __cdecl -[DLWLowSocket lwipContext:outputPacket:](DLWLowSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19

  v6 = objc_retain(a4);
  if ( -[DLWLowSocket isCurrentLwipContext:](self, "isCurrentLwipContext:", a3) )
    -[DLWLowSocket forwardRawPacket:](self, "forwardRawPacket:", v6);
  objc_release(v6);
}