// -[DLWSudokuConfig intValueForKey:fallback:] @ 0x100114738
int __cdecl -[DLWSudokuConfig intValueForKey:fallback:](DLWSudokuConfig *self, SEL a2, id a3, int a4)
{
  id v6; // x21
  NSDictionary *v7; // x22
  id v8; // x20

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig options](self, "options"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  objc_release(v7);
  if ( v8 && (objc_opt_respondsToSelector(v8, "intValue") & 1) != 0 )
    a4 = (unsigned int)objc_msgSend(v8, "intValue");
  objc_release(v8);
  return a4;
}
