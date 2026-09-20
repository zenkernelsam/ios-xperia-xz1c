// -[DLWTailscaleSocket closeAndResetPackets] @ 0x1001361a4
void __cdecl -[DLWTailscaleSocket closeAndResetPackets](DLWTailscaleSocket *self, SEL a2)
{
  -[DLWTailscaleSocket cleanup](self, "cleanup");
  -[DLWLowSocket resetPendingPackets](self, "resetPendingPackets");
}
