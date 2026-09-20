// -[FMResultSet doubleForColumn:] @ 0x10023ebf0
double __cdecl -[FMResultSet doubleForColumn:](FMResultSet *self, SEL a2, id a3)
{
  double result; // d0

  -[FMResultSet doubleForColumnIndex:](
    self,
    "doubleForColumnIndex:",
    -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
  return result;
}
