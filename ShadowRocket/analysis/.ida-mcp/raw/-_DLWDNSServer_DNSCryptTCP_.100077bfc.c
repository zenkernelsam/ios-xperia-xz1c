// -[DLWDNSServer DNSCryptTCP] @ 0x100077bfc
bool __cdecl -[DLWDNSServer DNSCryptTCP](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v3; // x19
  id v4; // x20
  unsigned __int8 v5; // w21
  NSDictionary *v6; // x22
  id v7; // x23

  if ( !-[DLWDNSServer isDNSCrypt](self, "isDNSCrypt") )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("tcp")));
  if ( ((unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("true")) & 1) != 0 )
  {
    v5 = 1;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("force-tcp")));
    v5 = (unsigned __int8)objc_msgSend(v7, "isEqualToString:", CFSTR("true"));
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v4);
  objc_release(v3);
  return v5;
}
