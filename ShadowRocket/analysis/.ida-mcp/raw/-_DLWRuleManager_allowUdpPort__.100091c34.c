// -[DLWRuleManager allowUdpPort:] @ 0x100091c34
bool __cdecl -[DLWRuleManager allowUdpPort:](DLWRuleManager *self, SEL a2, unsigned __int16 a3)
{
  unsigned int v3; // w21
  NSIndexSet *v5; // x19
  NSIndexSet *v6; // x20
  NSIndexSet *v7; // x22
  unsigned __int8 v8; // w21

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager udpWhitelist](self, "udpWhitelist"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager udpWhitelist](self, "udpWhitelist"));
    if ( -[NSIndexSet count](v6, "count") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager udpWhitelist](self, "udpWhitelist"));
      v8 = -[NSIndexSet containsIndex:](v7, "containsIndex:", v3);
      objc_release(v7);
    }
    else
    {
      v8 = 1;
    }
    objc_release(v6);
  }
  else
  {
    v8 = 1;
  }
  objc_release(v5);
  return v8;
}
