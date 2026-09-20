// -[DLWPolicyFeedback serverLogName] @ 0x1000a10e0
id __cdecl -[DLWPolicyFeedback serverLogName](DLWPolicyFeedback *self, SEL a2)
{
  NSString *v2; // x0
  NSString *v3; // x19
  __CFString *v4; // x20
  __CFString *v5; // x0

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self->_server, "uuid"));
  v3 = v2;
  if ( v2 )
    v4 = (__CFString *)v2;
  else
    v4 = CFSTR("DIRECT");
  v5 = objc_retainAutoreleaseReturnValue(v4);
  objc_release(v3);
  return v4;
}
