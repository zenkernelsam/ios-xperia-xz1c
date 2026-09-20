// -[DLWDNSServer isProxyOverHost:] @ 0x100078bc8
bool __cdecl -[DLWDNSServer isProxyOverHost:](DLWDNSServer *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServer *v5; // x21
  NSString *v6; // x22
  unsigned __int8 v7; // w20

  v4 = objc_retain(a3);
  if ( -[DLWDNSServer hasNewProxy](self, "hasNewProxy") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy server](self->_policy, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v5, "host"));
    v7 = (unsigned __int8)objc_msgSend(v4, "isEqualToString:", v6);
    objc_release(v6);
    objc_release(v5);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  return v7;
}
