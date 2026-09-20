// -[NSObject logDescriptionWithIndent:] @ 0x100126308
id __cdecl -[NSObject logDescriptionWithIndent:](NSObject *self, SEL a2, unsigned __int64 a3)
{
  __int64 v5; // x0
  __int64 v6; // x0
  __int64 v7; // x0
  __CFString *v8; // x0
  __CFString *v9; // x19
  __int64 v11; // x0
  NSObject *v12; // x20
  __CFString *v13; // x0

  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(self, v5) & 1) != 0
    || (v6 = objc_opt_class(&OBJC_CLASS___NSArray), (objc_opt_isKindOfClass(self, v6) & 1) != 0)
    || (v7 = objc_opt_class(&OBJC_CLASS___NSSet), (objc_opt_isKindOfClass(self, v7) & 1) != 0) )
  {
    v8 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSObject log_descriptionWithIndent:](self, "log_descriptionWithIndent:", a3));
LABEL_5:
    v9 = v8;
    return objc_autoreleaseReturnValue(v9);
  }
  v11 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(self, v11) & 1) == 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[NSObject description](self, "description"));
    goto LABEL_5;
  }
  v12 = objc_retain(self);
  if ( -[NSObject length](v12, "length") )
    v13 = (__CFString *)v12;
  else
    v13 = CFSTR("\"\"");
  v9 = objc_retain(v13);
  objc_release(v12);
  return objc_autoreleaseReturnValue(v9);
}
