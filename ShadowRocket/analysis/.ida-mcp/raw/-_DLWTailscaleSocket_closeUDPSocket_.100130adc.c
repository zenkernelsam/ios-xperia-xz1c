// -[DLWTailscaleSocket closeUDPSocket] @ 0x100130adc
void __cdecl -[DLWTailscaleSocket closeUDPSocket](DLWTailscaleSocket *self, SEL a2)
{
  -[DLWTailscaleSocket closeUDP4Socket](self, "closeUDP4Socket");
  -[DLWTailscaleSocket closeUDP6Socket](self, "closeUDP6Socket");
  -[DLWTailscaleSocket refreshLocalEndpoints](self, "refreshLocalEndpoints");
}
