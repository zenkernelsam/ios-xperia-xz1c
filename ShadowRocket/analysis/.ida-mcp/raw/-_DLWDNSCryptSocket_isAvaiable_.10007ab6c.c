// -[DLWDNSCryptSocket isAvaiable] @ 0x10007ab6c size=0x58
bool __cdecl -[DLWDNSCryptSocket isAvaiable](DLWDNSCryptSocket *self, SEL a2)
{
  if ( -[DLWDNSBaseSocket failed](self, "failed") || -[DLWDNSCryptSocket closed](self, "closed") )
    return 0;
  if ( -[DLWDNSBaseSocket connected](self, "connected") )
    return 1;
  return -[DLWDNSBaseSocket pending](self, "pending");
}