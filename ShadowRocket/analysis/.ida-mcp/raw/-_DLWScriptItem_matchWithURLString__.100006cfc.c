// -[DLWScriptItem matchWithURLString:] @ 0x100006cfc
bool __cdecl -[DLWScriptItem matchWithURLString:](DLWScriptItem *self, SEL a2, id a3)
{
  id v4; // x19
  NSRegularExpression *v5; // x0
  bool v6; // w20
  NSRegularExpression *v7; // x21
  NSRegularExpression *v8; // x20
  NSTextCheckingResult *v9; // x21

  v4 = objc_retain(a3);
  if ( !-[DLWScriptItem error](self, "error") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem regex](self, "regex"));
    if ( v5 )
    {
      objc_release(v5);
    }
    else if ( !self->re )
    {
      -[DLWScriptItem compileExpression](self, "compileExpression");
    }
  }
  if ( -[DLWScriptItem error](self, "error") )
  {
    v6 = 0;
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem regex](self, "regex"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem regex](self, "regex"));
      v9 = objc_retainAutoreleasedReturnValue(
             -[NSRegularExpression firstMatchInString:options:range:](
               v8,
               "firstMatchInString:options:range:",
               v4,
               0,
               0,
               objc_msgSend(v4, "length")));
      objc_release(v8);
      v6 = v9 != 0;
      objc_release(v9);
    }
    else
    {
      v6 = (unsigned int)pcre_exec(
                           self->re,
                           self->extra,
                           objc_msgSend(objc_retainAutorelease(v4), "UTF8String"),
                           objc_msgSend(v4, "lengthOfBytesUsingEncoding:", 4),
                           0,
                           0,
                           0,
                           0) == 0;
    }
  }
  objc_release(v4);
  return v6;
}
