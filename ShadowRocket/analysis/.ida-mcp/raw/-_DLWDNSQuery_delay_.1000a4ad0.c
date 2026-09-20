// -[DLWDNSQuery delay] @ 0x1000a4ad0
void __cdecl -[DLWDNSQuery delay](DLWDNSQuery *self, SEL a2)
{
  if ( -[DLWDNSQuery timeoutActive](self, "timeoutActive") )
    -[DLWDNSQuery setNextRetryTime:](self, "setNextRetryTime:", CFAbsoluteTimeGetCurrent() + 2.0);
}
