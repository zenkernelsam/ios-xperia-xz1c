// -[DLWRuleManager fileName] @ 0x100086cc8
NSString *__cdecl -[DLWRuleManager fileName](DLWRuleManager *self, SEL a2)
{
  NSString *fileName; // x0
  id v4; // x20
  NSString *v5; // x0
  NSString *v6; // x8

  fileName = self->_fileName;
  if ( !fileName )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "configRuleFileName"));
    v6 = self->_fileName;
    self->_fileName = v5;
    objc_release(v6);
    objc_release(v4);
    fileName = self->_fileName;
    if ( !fileName )
    {
      self->_fileName = (NSString *)CFSTR("default.db");
      objc_release(0);
      fileName = self->_fileName;
    }
  }
  return objc_autoreleaseReturnValue(objc_retain(fileName));
}
