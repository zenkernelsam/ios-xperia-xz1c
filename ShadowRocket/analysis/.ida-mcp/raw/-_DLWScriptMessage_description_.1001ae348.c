// -[DLWScriptMessage description] @ 0x1001ae348
id __cdecl -[DLWScriptMessage description](DLWScriptMessage *self, SEL a2)
{
  __int64 v3; // x21
  NSString *v4; // x0
  NSString *v5; // x19
  const __CFString *v6; // x8
  NSString *v7; // x20

  v3 = objc_opt_class(self);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage name](self, "name"));
  v5 = v4;
  v6 = &stru_100735290;
  if ( v4 )
    v6 = (const __CFString *)v4;
  v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("<%@: name:%@>"), v3, v6));
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
