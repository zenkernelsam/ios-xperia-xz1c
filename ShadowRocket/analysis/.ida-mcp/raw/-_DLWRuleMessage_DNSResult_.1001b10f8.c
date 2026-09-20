// -[DLWRuleMessage DNSResult] @ 0x1001b10f8
id __cdecl -[DLWRuleMessage DNSResult](DLWRuleMessage *self, SEL a2)
{
  __CFString *v3; // x0
  __CFString *v4; // x20
  __CFString *v5; // x19

  if ( -[DLWRuleMessage resolved](self, "resolved") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleMessage dnsResult](self, "dnsResult"));
    v4 = v3;
    if ( !v3 )
      v3 = &stru_100735290;
    v5 = objc_retain(v3);
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  return objc_autoreleaseReturnValue(v5);
}
