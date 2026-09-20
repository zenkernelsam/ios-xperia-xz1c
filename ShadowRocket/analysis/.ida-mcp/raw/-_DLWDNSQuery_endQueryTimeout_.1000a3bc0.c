// -[DLWDNSQuery endQueryTimeout] @ 0x1000a3bc0
void __cdecl -[DLWDNSQuery endQueryTimeout](DLWDNSQuery *self, SEL a2)
{
  -[DLWDNSQuery setTimeoutActive:](self, "setTimeoutActive:", 0);
}
