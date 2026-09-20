// -[DLWTailscaleSocket lwipContext:outputPacket:] @ 0x100136578
void __cdecl -[DLWTailscaleSocket lwipContext:outputPacket:](DLWTailscaleSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19

  v6 = objc_retain(a4);
  if ( -[DLWLowSocket isCurrentLwipContext:](self, "isCurrentLwipContext:", a3) )
    -[DLWLowSocket forwardRawPacket:](self, "forwardRawPacket:", v6);
  objc_release(v6);
}
