// -[DLWRuleManager ruleOfUrl:userAgent:host:port:] @ 0x10009186c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWRuleManager ruleOfUrl:userAgent:host:port:](
        DLWRuleManager *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        unsigned __int16 a6)
{
  __int64 v6; // x20
  id v8; // x19
  DLWIntervalMap *v9; // x22
  id v10; // x0
  void *v11; // x20

  v6 = a6;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUrl:userAgent:host:](self, "ruleOfUrl:userAgent:host:", a3, a4, a5));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
  objc_release(v9);
  if ( v9 )
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDstPort:last:](self, "ruleOfDstPort:last:", v6, v8));
  else
    v10 = objc_retain(v8);
  v11 = v10;
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}
