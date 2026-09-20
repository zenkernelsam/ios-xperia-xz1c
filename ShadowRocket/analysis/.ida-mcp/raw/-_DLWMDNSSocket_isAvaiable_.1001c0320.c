// -[DLWMDNSSocket isAvaiable] @ 0x1001c0320
bool __cdecl -[DLWMDNSSocket isAvaiable](DLWMDNSSocket *self, SEL a2)
{
  if ( -[DLWDNSBaseSocket failed](self, "failed") )
    return 0;
  else
    return -[DLWDNSBaseSocket connected](self, "connected");
}
