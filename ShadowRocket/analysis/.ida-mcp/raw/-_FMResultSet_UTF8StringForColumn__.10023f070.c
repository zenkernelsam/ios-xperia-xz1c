// -[FMResultSet UTF8StringForColumn:] @ 0x10023f070
const char *__cdecl -[FMResultSet UTF8StringForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet UTF8StringForColumnIndex:](
           self,
           "UTF8StringForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
