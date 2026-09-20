// -[DLWRuleManager setupMmdb] @ 0x100087590
void __cdecl -[DLWRuleManager setupMmdb](DLWRuleManager *self, SEL a2)
{
  MMDB *v3; // x20
  id v4; // x20
  id v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mmdb](self, "mmdb"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[MMDB country](&OBJC_CLASS___MMDB, "country"));
    -[DLWRuleManager setMmdb:](self, "setMmdb:", v4);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(+[MMDB asn](&OBJC_CLASS___MMDB, "asn"));
    -[DLWRuleManager setAsnMmdb:](self, "setAsnMmdb:", v5);
    objc_release(v5);
  }
}
