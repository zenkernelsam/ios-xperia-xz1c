// -[DLWRuleResult group] @ 0x1001be9a0
id __cdecl -[DLWRuleResult group](DLWRuleResult *self, SEL a2)
{
  DLWRuleResult *v3; // x0
  id group; // x0
  void *v5; // x19
  id v6; // x20

  v3 = self->_result;
  if ( v3 )
  {
    group = objc_retainAutoreleasedReturnValue(-[DLWRuleResult group](v3, "group"));
    v5 = group;
    if ( !group )
      group = self->_group;
    v6 = objc_retain(group);
    objc_release(v5);
  }
  else
  {
    v6 = objc_retain(self->_group);
  }
  return objc_autoreleaseReturnValue(v6);
}
