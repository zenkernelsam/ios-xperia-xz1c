// -[FMResultSet kvcMagic:] @ 0x10023e4a0
void __cdecl -[FMResultSet kvcMagic:](FMResultSet *self, SEL a2, id a3)
{
  id v4; // x20
  int v5; // w0
  int v6; // w21
  int i; // w22
  const unsigned __int8 *v8; // x0
  NSString *v9; // x23
  NSString *v10; // x24

  v4 = objc_retain(a3);
  v5 = sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"));
  if ( v5 >= 1 )
  {
    v6 = v5;
    for ( i = 0; i != v6; ++i )
    {
      v8 = sqlite3_column_text((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), i);
      if ( v8 )
      {
        v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v8));
        v10 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithUTF8String:](
                  &OBJC_CLASS___NSString,
                  "stringWithUTF8String:",
                  sqlite3_column_name((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), i)));
        objc_msgSend(v4, "setValue:forKey:", v9, v10);
        objc_release(v10);
        objc_release(v9);
      }
    }
  }
  objc_release(v4);
}
