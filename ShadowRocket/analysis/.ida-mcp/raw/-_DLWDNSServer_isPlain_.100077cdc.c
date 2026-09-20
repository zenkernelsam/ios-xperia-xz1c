// -[DLWDNSServer isPlain] @ 0x100077cdc
bool __cdecl -[DLWDNSServer isPlain](DLWDNSServer *self, SEL a2)
{
  if ( -[DLWDNSServer isTCP](self, "isTCP") )
    return 1;
  if ( -[DLWDNSServer type](self, "type") )
    return 0;
  return -[DLWDNSServer port](self, "port") != 853;
}
