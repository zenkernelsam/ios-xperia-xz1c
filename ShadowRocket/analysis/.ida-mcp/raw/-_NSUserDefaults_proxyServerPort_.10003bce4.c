// -[NSUserDefaults proxyServerPort] @ 0x10003bce4
unsigned __int16 __cdecl -[NSUserDefaults proxyServerPort](NSUserDefaults *self, SEL a2)
{
  unsigned __int16 v2; // w0

  v2 = (unsigned __int16)-[NSUserDefaults integerForKey:](
                           self,
                           "integerForKey:",
                           CFSTR("group.com.liguangming.ProxyServerPort"));
  if ( v2 )
    return v2;
  else
    return 1082;
}
