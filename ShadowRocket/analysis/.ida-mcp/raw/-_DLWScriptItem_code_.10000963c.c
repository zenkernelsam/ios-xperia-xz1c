// -[DLWScriptItem code] @ 0x10000963c
NSString *__cdecl -[DLWScriptItem code](DLWScriptItem *self, SEL a2)
{
  NSString *code; // x0
  NSString **p_code; // x19
  NSString *v5; // x21
  NSURL *v6; // x22

  p_code = &self->_code;
  code = self->_code;
  if ( code )
  {
    v5 = objc_retain(code);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem fileURL](self, "fileURL"));
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithContentsOfURL:encoding:error:](
             &OBJC_CLASS___NSString,
             "stringWithContentsOfURL:encoding:error:",
             v6,
             4,
             0));
    objc_release(v6);
    if ( -[DLWScriptItem isDns](self, "isDns") || -[DLWScriptItem isRule](self, "isRule") )
      objc_storeStrong((id *)p_code, v5);
  }
  return objc_autoreleaseReturnValue(v5);
}
