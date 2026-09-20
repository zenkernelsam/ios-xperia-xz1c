// -[DLWDNSServer noH3] @ 0x100077e0c
bool __cdecl -[DLWDNSServer noH3](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v3; // x19
  id v4; // x20
  bool v5; // w21
  NSDictionary *v6; // x22
  id v7; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("no-h3")));
  if ( ((unsigned int)objc_msgSend(CFSTR("true"), "isEqualToString:", v4) & 1) != 0 )
  {
    v5 = 1;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("h3")));
    if ( ((unsigned int)objc_msgSend(CFSTR("false"), "isEqualToString:", v7) & 1) != 0 )
      v5 = 1;
    else
      v5 = -[DLWDNSServer isInProxyPass](self, "isInProxyPass");
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v4);
  objc_release(v3);
  return v5;
}
