// -[FMResultSet intForColumn:] @ 0x10023ea90
int __cdecl -[FMResultSet intForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet intForColumnIndex:](
           self,
           "intForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
