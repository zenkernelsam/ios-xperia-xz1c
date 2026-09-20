// -[DLWServer shouldCloseOnChainMissing] @ 0x1000af1d4
bool __cdecl -[DLWServer shouldCloseOnChainMissing](DLWServer *self, SEL a2)
{
  _BOOL4 v2; // w0
  DLWRuleManager *v3; // x19
  unsigned __int8 v4; // w20

  v2 = -[DLWServer isChainMissing](self, "isChainMissing");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v4 = -[DLWRuleManager closeIfProxyChainMissing](v3, "closeIfProxyChainMissing");
    objc_release(v3);
    LOBYTE(v2) = v4;
  }
  return v2;
}
