// -[DLWScriptUtilsBridge geoip:] @ 0x100102764
id __cdecl -[DLWScriptUtilsBridge geoip:](DLWScriptUtilsBridge *self, SEL a2, id a3)
{
  id v3; // x20
  DLWRuleManager *v4; // x21
  id v5; // x19

  if ( a3 )
  {
    v3 = objc_retain(a3);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupGeoCode:](v4, "lookupGeoCode:", v3));
    objc_release(v3);
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  return objc_autoreleaseReturnValue(v5);
}
