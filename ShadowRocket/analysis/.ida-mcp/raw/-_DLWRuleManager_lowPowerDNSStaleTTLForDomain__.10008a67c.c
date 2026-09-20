// -[DLWRuleManager lowPowerDNSStaleTTLForDomain:] @ 0x10008a67c
double __cdecl -[DLWRuleManager lowPowerDNSStaleTTLForDomain:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  double v5; // d8
  DLWDomainTrie *v6; // x21
  void *v7; // x22
  id v8; // x20
  NSNumber *v9; // x21
  unsigned int v10; // w22

  v4 = objc_retain(a3);
  v5 = 0.0;
  if ( -[DLWRuleManager lowPowerMode](self, "lowPowerMode") && objc_msgSend(v4, "length") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lowPowerSystemDomainTrie](self, "lowPowerSystemDomainTrie"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDomainTrie searchDomain:](v6, "searchDomain:", v7));
    objc_release(v7);
    objc_release(v6);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 2));
      v10 = (unsigned int)objc_msgSend(v8, "isEqualToNumber:", v9);
      objc_release(v9);
      if ( v10 )
        v5 = 21600.0;
      else
        v5 = 1800.0;
    }
    objc_release(v8);
  }
  objc_release(v4);
  return v5;
}
