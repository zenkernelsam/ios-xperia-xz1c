// -[DLWDNSQuery maybeStartWithQueue:] @ 0x1000a427c
void __cdecl -[DLWDNSQuery maybeStartWithQueue:](DLWDNSQuery *self, SEL a2, id a3)
{
  id v4; // x19

  v4 = objc_retain(a3);
  if ( !-[DLWDNSQuery timeoutActive](self, "timeoutActive") )
    -[DLWDNSQuery startWithQueue:](self, "startWithQueue:", v4);
  objc_release(v4);
}
