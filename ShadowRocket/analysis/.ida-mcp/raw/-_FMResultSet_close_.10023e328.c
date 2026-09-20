// -[FMResultSet close] @ 0x10023e328
void __cdecl -[FMResultSet close](FMResultSet *self, SEL a2)
{
  FMStatement *statement; // x0

  -[FMStatement reset](self->_statement, "reset");
  statement = self->_statement;
  self->_statement = 0;
  objc_release(statement);
  -[FMDatabase resultSetDidClose:](self->_parentDB, "resultSetDidClose:", self);
  -[FMResultSet setParentDB:](self, "setParentDB:", 0);
}
