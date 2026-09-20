// -[DLWSudokuConfig httpMaskOptionForKey:] @ 0x1001147d4
id __cdecl -[DLWSudokuConfig httpMaskOptionForKey:](DLWSudokuConfig *self, SEL a2, id a3)
{
  id v4; // x19
  NSDictionary *v5; // x21
  id v6; // x20
  __int64 v7; // x0
  void *v8; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig options](self, "options"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("httpmask")));
  objc_release(v5);
  v7 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v6, v7) & 1) != 0 )
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", v4));
  else
    v8 = 0;
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
