// -[FMResultSet .cxx_destruct] @ 0x10023f3ac
void __cdecl -[FMResultSet .cxx_destruct](FMResultSet *self, SEL a2)
{
  objc_storeStrong((id *)&self->_statement, 0);
  objc_storeStrong((id *)&self->_query, 0);
  objc_storeStrong((id *)&self->_parentDB, 0);
  objc_storeStrong((id *)&self->_columnNameToIndexMap, 0);
}
