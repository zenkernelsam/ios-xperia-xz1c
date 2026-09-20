// -[DLWSudokuConfig optionForKey:] @ 0x1001146cc
id __cdecl -[DLWSudokuConfig optionForKey:](DLWSudokuConfig *self, SEL a2, id a3)
{
  id v4; // x20
  NSDictionary *v5; // x19
  id v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig options](self, "options"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
