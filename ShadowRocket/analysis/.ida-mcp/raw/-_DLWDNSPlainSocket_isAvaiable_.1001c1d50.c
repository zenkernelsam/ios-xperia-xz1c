// -[DLWDNSPlainSocket isAvaiable] @ 0x1001c1d50 size=0x5c
bool __cdecl -[DLWDNSPlainSocket isAvaiable](DLWDNSPlainSocket *self, SEL a2)
{
  if ( -[DLWDNSBaseSocket failed](self, "failed") )
    return 0;
  if ( -[DLWDNSBaseSocket connected](self, "connected") || -[DLWDNSPlainSocket rxPackets](self, "rxPackets") )
    return 1;
  return -[DLWDNSPlainSocket txPackets](self, "txPackets") < 0x14;
}