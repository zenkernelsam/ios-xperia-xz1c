// -[FMResultSet objectForColumnIndex:] @ 0x10023f09c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[FMResultSet objectForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  __int64 v3; // x19
  int v5; // w0
  NSNumber *v6; // x0

  if ( a3 < 0 )
  {
    v6 = 0;
  }
  else
  {
    v3 = *(_QWORD *)&a3;
    if ( sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement")) <= a3 )
    {
      v6 = 0;
    }
    else
    {
      v5 = sqlite3_column_type((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), v3);
      switch ( v5 )
      {
        case 4:
          v6 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[FMResultSet dataForColumnIndex:](self, "dataForColumnIndex:", v3));
          if ( !v6 )
            goto LABEL_14;
          break;
        case 2:
          -[FMResultSet doubleForColumnIndex:](self, "doubleForColumnIndex:", v3);
          v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
          if ( !v6 )
            goto LABEL_14;
          break;
        case 1:
          v6 = objc_retainAutoreleasedReturnValue(
                 +[NSNumber numberWithLongLong:](
                   &OBJC_CLASS___NSNumber,
                   "numberWithLongLong:",
                   -[FMResultSet longLongIntForColumnIndex:](self, "longLongIntForColumnIndex:", v3)));
          if ( !v6 )
LABEL_14:
            v6 = objc_retainAutoreleasedReturnValue(+[NSNull null](&OBJC_CLASS___NSNull, "null"));
          break;
        default:
          v6 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[FMResultSet stringForColumnIndex:](self, "stringForColumnIndex:", v3));
          if ( v6 )
            return objc_autoreleaseReturnValue(v6);
          goto LABEL_14;
      }
    }
  }
  return objc_autoreleaseReturnValue(v6);
}
