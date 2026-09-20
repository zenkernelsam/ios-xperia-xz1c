// -[FMResultSet offsetsForColumnIndex:] @ 0x10023b7d8
id __cdecl -[FMResultSet offsetsForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  FMStatement *v4; // x20
  const unsigned __int8 *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[FMResultSet statement](self, "statement"));
  v5 = sqlite3_column_text((sqlite3_stmt *)-[FMStatement statement](v4, "statement"), a3);
  objc_release(v4);
  return objc_autoreleaseReturnValue(-[FMTextOffsets initWithDBOffsets:](objc_alloc(&OBJC_CLASS___FMTextOffsets), "initWithDBOffsets:", v5));
}
