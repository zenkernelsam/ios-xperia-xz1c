// -[DLWDNSServer isDoT] @ 0x100077b54
bool __cdecl -[DLWDNSServer isDoT](DLWDNSServer *self, SEL a2)
{
  if ( -[DLWDNSServer type](self, "type") == 2 )
    return 1;
  if ( -[DLWDNSServer type](self, "type") )
    return 0;
  return -[DLWDNSServer port](self, "port") == 853;
}
