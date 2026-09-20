// -[NSUserDefaults tlsLibrary] @ 0x10003bbfc
NSString *__cdecl -[NSUserDefaults tlsLibrary](NSUserDefaults *self, SEL a2)
{
  __CFString *v2; // x0
  __CFString *v3; // x19
  __CFString *v4; // x20
  __CFString *v5; // x0

  v2 = (__CFString *)objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, "tlsLibrary"));
  v3 = v2;
  if ( v2 )
    v4 = v2;
  else
    v4 = CFSTR("OpenSSL");
  v5 = objc_retainAutoreleaseReturnValue(v4);
  objc_release(v3);
  return &v4->isa;
}
