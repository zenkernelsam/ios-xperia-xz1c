// -[FMResultSet dateForColumn:] @ 0x10023ecf4
id __cdecl -[FMResultSet dateForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet dateForColumnIndex:](
           self,
           "dateForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
