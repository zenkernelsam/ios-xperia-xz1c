// -[FMResultSet dateForColumnIndex:] @ 0x10023ed1c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[FMResultSet dateForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  __int64 v3; // x19
  int v5; // w0
  NSDate *v6; // x21
  FMDatabase *parentDB; // x21
  id v8; // x19

  v3 = *(_QWORD *)&a3;
  v5 = sqlite3_column_type((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
  v6 = 0;
  if ( (v3 & 0x80000000) == 0 && v5 != 5 )
  {
    if ( sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement")) <= (int)v3 )
    {
      v6 = 0;
    }
    else if ( -[FMDatabase hasDateFormatter](self->_parentDB, "hasDateFormatter") )
    {
      parentDB = self->_parentDB;
      v8 = objc_retainAutoreleasedReturnValue(-[FMResultSet stringForColumnIndex:](self, "stringForColumnIndex:", v3));
      v6 = (NSDate *)objc_retainAutoreleasedReturnValue(-[FMDatabase dateFromString:](parentDB, "dateFromString:", v8));
      objc_release(v8);
    }
    else
    {
      -[FMResultSet doubleForColumnIndex:](self, "doubleForColumnIndex:", v3);
      v6 = objc_retainAutoreleasedReturnValue(+[NSDate dateWithTimeIntervalSince1970:](&OBJC_CLASS___NSDate, "dateWithTimeIntervalSince1970:"));
    }
  }
  return objc_autoreleaseReturnValue(v6);
}
