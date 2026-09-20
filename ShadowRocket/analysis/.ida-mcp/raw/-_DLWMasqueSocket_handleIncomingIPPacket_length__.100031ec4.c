// -[DLWMasqueSocket handleIncomingIPPacket:length:] @ 0x100031ec4
// attributes: thunk
void __cdecl -[DLWMasqueSocket handleIncomingIPPacket:length:](
        DLWMasqueSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  -[DLWLowSocket handleIncomingIPPacketWithBytes:length:](self, "handleIncomingIPPacketWithBytes:length:", a3, a4);
}
