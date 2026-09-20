// -[DLWHTTP2RuleMatcher finalHost] @ 0x1000a7dec
id __cdecl -[DLWHTTP2RuleMatcher finalHost](DLWHTTP2RuleMatcher *self, SEL a2)
{
  NSString *v3; // x0
  NSString *v4; // x19
  NSString *v5; // x0
  NSString *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher host](self, "host"));
  v4 = v3;
  if ( v3 )
    v5 = objc_retain(v3);
  else
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher domain](self, "domain"));
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
