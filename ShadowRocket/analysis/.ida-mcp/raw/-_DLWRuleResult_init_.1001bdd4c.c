// -[DLWRuleResult init] @ 0x1001bdd4c
DLWRuleResult *__cdecl -[DLWRuleResult init](DLWRuleResult *self, SEL a2)
{
  DLWRuleResult *v2; // x0
  DLWRuleResult *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWRuleResult;
  v2 = -[DLWRuleResult init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWRuleResult setValue:](v2, "setValue:", 0);
  return v3;
}
