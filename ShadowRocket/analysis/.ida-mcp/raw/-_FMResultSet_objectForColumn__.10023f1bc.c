// -[FMResultSet objectForColumn:] @ 0x10023f1bc
id __cdecl -[FMResultSet objectForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet objectForColumnIndex:](
           self,
           "objectForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
