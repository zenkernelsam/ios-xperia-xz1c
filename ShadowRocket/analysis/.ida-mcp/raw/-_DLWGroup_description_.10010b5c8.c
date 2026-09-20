// -[DLWGroup description] @ 0x10010b5c8
NSString *__cdecl -[DLWGroup description](DLWGroup *self, SEL a2)
{
  NSString *v2; // x0
  NSString *v3; // x19
  __CFString *v4; // x20
  __CFString *v5; // x0

  v2 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](self, "name"));
  v3 = v2;
  if ( v2 )
    v4 = (__CFString *)v2;
  else
    v4 = CFSTR("<group>");
  v5 = objc_retainAutoreleaseReturnValue(v4);
  objc_release(v3);
  return &v4->isa;
}
