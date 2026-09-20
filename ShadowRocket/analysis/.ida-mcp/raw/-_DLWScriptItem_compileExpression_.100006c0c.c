// -[DLWScriptItem compileExpression] @ 0x100006c0c
void __cdecl -[DLWScriptItem compileExpression](DLWScriptItem *self, SEL a2)
{
  id v3; // x20
  real_pcre *re; // x0
  id v5; // x21
  NSRegularExpression *v6; // x20
  __int64 v7; // x22
  __int64 v8; // [xsp+8h] [xbp-38h] BYREF
  _BYTE v9[4]; // [xsp+14h] [xbp-2Ch] BYREF
  _BYTE v10[8]; // [xsp+18h] [xbp-28h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem pattern](self, "pattern"));
  self->re = (real_pcre *)pcre_compile(objc_msgSend(objc_retainAutorelease(v3), "UTF8String"), 0, v10, v9, 0);
  objc_release(v3);
  re = self->re;
  if ( re )
  {
    self->extra = (pcre_extra *)pcre_study(re, 0, v10);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem pattern](self, "pattern"));
    v8 = 0;
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSRegularExpression regularExpressionWithPattern:options:error:](
             &OBJC_CLASS___NSRegularExpression,
             "regularExpressionWithPattern:options:error:",
             v5,
             0,
             &v8));
    v7 = v8;
    -[DLWScriptItem setRegex:](self, "setRegex:", v6);
    objc_release(v6);
    objc_release(v5);
    if ( v7 )
      -[DLWScriptItem setError:](self, "setError:", 1);
  }
}
