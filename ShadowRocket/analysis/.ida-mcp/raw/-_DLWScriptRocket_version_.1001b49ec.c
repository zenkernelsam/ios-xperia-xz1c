// -[DLWScriptRocket version] @ 0x1001b49ec
NSString *__cdecl -[DLWScriptRocket version](DLWScriptRocket *self, SEL a2)
{
  NSString *version; // x0
  NSBundle *v4; // x20
  NSString *v5; // x0
  NSString *v6; // x8

  version = self->_version;
  if ( !version )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
    v5 = (NSString *)objc_retainAutoreleasedReturnValue(
                       -[NSBundle objectForInfoDictionaryKey:](
                         v4,
                         "objectForInfoDictionaryKey:",
                         CFSTR("CFBundleShortVersionString")));
    v6 = self->_version;
    self->_version = v5;
    objc_release(v6);
    objc_release(v4);
    version = self->_version;
  }
  return objc_retainAutoreleaseReturnValue(version);
}
