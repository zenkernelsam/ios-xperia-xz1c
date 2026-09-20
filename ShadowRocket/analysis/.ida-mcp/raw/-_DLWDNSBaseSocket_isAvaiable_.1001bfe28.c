// -[DLWDNSBaseSocket isAvaiable] @ 0x1001bfe28 size=0x68
bool __cdecl -[DLWDNSBaseSocket isAvaiable](DLWDNSBaseSocket *self, SEL a2)
{
  if ( -[DLWDNSBaseSocket failed](self, "failed") )
    return 0;
  if ( -[DLWDNSBaseSocket connected](self, "connected")
    || -[DLWDNSBaseSocket pending](self, "pending")
    || -[DLWDNSBaseSocket rxPackets](self, "rxPackets") )
  {
    return 1;
  }
  return -[DLWDNSBaseSocket txPackets](self, "txPackets") < 0x14;
}