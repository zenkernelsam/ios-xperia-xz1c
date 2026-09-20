// -[DLWRuleResult isQUICBlocked] @ 0x1001bdee0
bool __cdecl -[DLWRuleResult isQUICBlocked](DLWRuleResult *self, SEL a2)
{
  DLWRuleResult *v3; // x19
  DLWRuleResult *v4; // x21
  unsigned __int8 v5; // w20

  if ( (-[DLWRuleResult flags](self, "flags") & 0x400) != 0 )
    return 1;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
    v5 = -[DLWRuleResult isQUICBlocked](v4, "isQUICBlocked");
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return v5;
}
