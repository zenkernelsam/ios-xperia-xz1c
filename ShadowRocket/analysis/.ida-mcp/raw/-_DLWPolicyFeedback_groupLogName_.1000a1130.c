// -[DLWPolicyFeedback groupLogName] @ 0x1000a1130
id __cdecl -[DLWPolicyFeedback groupLogName](DLWPolicyFeedback *self, SEL a2)
{
  id group; // x20
  __int64 v4; // x0
  id v5; // x20
  __int64 v6; // x0
  __CFString *v7; // x0
  __CFString *v8; // x0

  group = self->_group;
  v4 = objc_opt_class(&OBJC_CLASS___DLWGroup);
  if ( (objc_opt_isKindOfClass(group, v4) & 1) != 0
    || (v5 = self->_group, v6 = objc_opt_class(&OBJC_CLASS___DLWPolicyGroup), (objc_opt_isKindOfClass(v5, v6) & 1) != 0) )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(self->_group, "name"));
  }
  else
  {
    if ( self->_group )
      v8 = (__CFString *)self->_group;
    else
      v8 = CFSTR("AUTO");
    v7 = objc_retain(v8);
  }
  return objc_autoreleaseReturnValue(v7);
}
