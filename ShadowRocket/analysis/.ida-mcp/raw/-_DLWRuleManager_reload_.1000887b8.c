// -[DLWRuleManager reload] @ 0x1000887b8
void __cdecl -[DLWRuleManager reload](DLWRuleManager *self, SEL a2)
{
  DLWRuleManager *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](v2, "fileName"));
  -[DLWRuleManager loadWithFileName:routingType:](
    v2,
    "loadWithFileName:routingType:",
    v3,
    -[DLWRuleManager routingType](v2, "routingType"));
  objc_release(v3);
  objc_release(v2);
}
