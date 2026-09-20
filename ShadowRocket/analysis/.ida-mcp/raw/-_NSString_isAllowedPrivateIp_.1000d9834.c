// -[NSString isAllowedPrivateIp] @ 0x1000d9834
bool __cdecl -[NSString isAllowedPrivateIp](NSString *self, SEL a2)
{
  DLWRuleManager *v3; // x20
  unsigned __int8 v4; // w21

  if ( -[NSString length](self, "length")
    && (v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance")),
        v4 = -[DLWRuleManager allowPrivateIp](v3, "allowPrivateIp"),
        objc_release(v3),
        (v4 & 1) == 0) )
  {
    return -[NSString isReservedIP](self, "isReservedIP");
  }
  else
  {
    return 0;
  }
}
