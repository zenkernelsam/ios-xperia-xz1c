// -[FMResultSet typeForColumn:] @ 0x10023f1e4
int __cdecl -[FMResultSet typeForColumn:](FMResultSet *self, SEL a2, id a3)
{
  FMResultSet *v3; // x19
  FMStatement *statement; // x20
  id v5; // x21
  sqlite3_stmt *v6; // x20

  v3 = self;
  statement = self->_statement;
  v5 = objc_retain(a3);
  v6 = -[FMStatement statement](statement, "statement");
  LODWORD(v3) = -[FMResultSet columnIndexForName:](v3, "columnIndexForName:", v5);
  objc_release(v5);
  return sqlite3_column_type(v6, (int)v3);
}
