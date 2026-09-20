// -[FMResultSet bindWithArray:orDictionary:orVAList:] @ 0x10023f2b0
bool __cdecl -[FMResultSet bindWithArray:orDictionary:orVAList:](FMResultSet *self, SEL a2, id a3, id a4, char *a5)
{
  FMStatement *statement; // x22
  id v9; // x23
  id v10; // x20

  statement = self->_statement;
  v9 = objc_retain(a4);
  v10 = objc_retain(a3);
  -[FMStatement reset](statement, "reset");
  LOBYTE(a5) = -[FMDatabase bindStatement:WithArgumentsInArray:orDictionary:orVAList:](
                 self->_parentDB,
                 "bindStatement:WithArgumentsInArray:orDictionary:orVAList:",
                 -[FMStatement statement](self->_statement, "statement"),
                 v10,
                 v9,
                 a5);
  objc_release(v9);
  objc_release(v10);
  return (char)a5;
}
