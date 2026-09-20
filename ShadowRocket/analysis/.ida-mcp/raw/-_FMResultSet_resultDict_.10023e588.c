// -[FMResultSet resultDict] @ 0x10023e588
id __cdecl -[FMResultSet resultDict](FMResultSet *self, SEL a2)
{
  int v3; // w0
  NSMutableDictionary *v4; // x20
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  void *v7; // x0
  void *v8; // x22
  id v9; // x23
  void *v10; // x23
  void *v11; // x19

  v3 = sqlite3_data_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             v3));
    v5 = objc_retainAutoreleasedReturnValue(-[FMResultSet columnNameToIndexMap](self, "columnNameToIndexMap"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary keyEnumerator](v5, "keyEnumerator"));
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "nextObject"));
    if ( v7 )
    {
      v8 = v7;
      do
      {
        v9 = objc_retainAutoreleasedReturnValue(-[FMResultSet objectForColumnName:](self, "objectForColumnName:", v8));
        -[NSMutableDictionary setObject:forKey:](v4, "setObject:forKey:", v9, v8);
        objc_release(v9);
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "nextObject"));
        objc_release(v8);
        v8 = v10;
      }
      while ( v10 );
    }
    v11 = -[NSMutableDictionary copy](v4, "copy");
    objc_release(v6);
    objc_release(v4);
  }
  else
  {
    NSLog(&CFSTR("Warning: There seem to be no columns in this set.").isa);
    v11 = 0;
  }
  return objc_autoreleaseReturnValue(v11);
}
