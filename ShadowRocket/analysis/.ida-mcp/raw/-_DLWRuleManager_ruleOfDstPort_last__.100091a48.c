// -[DLWRuleManager ruleOfDstPort:last:] @ 0x100091a48
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWRuleManager ruleOfDstPort:last:](DLWRuleManager *self, SEL a2, unsigned __int16 a3, id a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWIntervalMap *v7; // x23
  void *v8; // x22
  id v9; // x21

  v4 = a3;
  v6 = objc_retain(a4);
  if ( (unsigned int)objc_msgSend(v6, "ruleType") != 13
    && (v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap")),
        v8 = -[DLWIntervalMap valueOfPort:](v7, "valueOfPort:", v4),
        objc_release(v7),
        v8)
    && (unsigned int)objc_msgSend(v6, "order") >= (unsigned int)v8 >> 16 )
  {
    v9 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
    objc_msgSend(v9, "setValue:", v8);
    objc_msgSend(v9, "setCidr:", v4);
  }
  else
  {
    v9 = objc_retain(v6);
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v9);
}
