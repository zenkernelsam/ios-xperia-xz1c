// -[FMResultSet columnIndexForName:] @ 0x10023e9e4
int __cdecl -[FMResultSet columnIndexForName:](FMResultSet *self, SEL a2, id a3)
{
  void *v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x20
  int v7; // w21

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "lowercaseString"));
  v5 = objc_retainAutoreleasedReturnValue(-[FMResultSet columnNameToIndexMap](self, "columnNameToIndexMap"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](v5, "objectForKey:", v4));
  objc_release(v5);
  if ( v6 )
  {
    v7 = (unsigned int)objc_msgSend(v6, "intValue");
  }
  else
  {
    NSLog(&CFSTR("Warning: I could not find the column named '%@'.").isa, v4);
    v7 = -1;
  }
  objc_release(v6);
  objc_release(v4);
  return v7;
}
