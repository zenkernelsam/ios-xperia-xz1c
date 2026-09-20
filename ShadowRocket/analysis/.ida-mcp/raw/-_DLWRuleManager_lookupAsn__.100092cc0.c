// -[DLWRuleManager lookupAsn:] @ 0x100092cc0
unsigned int __cdecl -[DLWRuleManager lookupAsn:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  MMDB *v5; // x20
  MMDB *v6; // x22
  unsigned int v7; // w21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asnMmdb](self, "asnMmdb"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asnMmdb](self, "asnMmdb"));
    v7 = -[MMDB lookupAsn:](v6, "lookupAsn:", v4);
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v5);
  objc_release(v4);
  return v7;
}
