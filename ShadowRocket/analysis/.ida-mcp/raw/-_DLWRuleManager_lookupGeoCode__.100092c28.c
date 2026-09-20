// -[DLWRuleManager lookupGeoCode:] @ 0x100092c28
id __cdecl -[DLWRuleManager lookupGeoCode:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  MMDB *v5; // x20
  MMDB *v6; // x22
  __CFString *v7; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mmdb](self, "mmdb"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mmdb](self, "mmdb"));
    v7 = (__CFString *)objc_retainAutoreleasedReturnValue(-[MMDB lookup:](v6, "lookup:", v4));
    objc_release(v6);
  }
  else
  {
    v7 = &stru_100735290;
  }
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
