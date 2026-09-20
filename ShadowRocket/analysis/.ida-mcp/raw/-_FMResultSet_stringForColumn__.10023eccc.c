// -[FMResultSet stringForColumn:] @ 0x10023eccc
id __cdecl -[FMResultSet stringForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet stringForColumnIndex:](
           self,
           "stringForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
