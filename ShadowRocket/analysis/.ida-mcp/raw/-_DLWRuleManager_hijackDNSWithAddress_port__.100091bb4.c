// -[DLWRuleManager hijackDNSWithAddress:port:] @ 0x100091bb4
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWRuleManager hijackDNSWithAddress:port:](
        DLWRuleManager *self,
        SEL a2,
        unsigned int a3,
        unsigned __int16 a4)
{
  __int64 v4; // x20
  __int64 v5; // x21
  DLWHijackDnsSet *v7; // x19
  DLWHijackDnsSet *v8; // x22
  unsigned __int8 v9; // w20

  v4 = a4;
  v5 = *(_QWORD *)&a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager hijackDnsSet](self, "hijackDnsSet"));
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager hijackDnsSet](self, "hijackDnsSet"));
    v9 = -[DLWHijackDnsSet containsAddress:port:](v8, "containsAddress:port:", v5, v4);
    objc_release(v8);
  }
  else
  {
    v9 = 0;
  }
  objc_release(v7);
  return v9;
}
