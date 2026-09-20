// -[FMResultSet longForColumn:] @ 0x10023eae0
signed __int64 __cdecl -[FMResultSet longForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet longForColumnIndex:](
           self,
           "longForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
