// -[FMDatabase .cxx_destruct] @ 0x10023b26c
void __cdecl -[FMDatabase .cxx_destruct](FMDatabase *self, SEL a2)
{
  objc_storeStrong((id *)&self->_databasePath, 0);
  objc_storeStrong((id *)&self->_cachedStatements, 0);
  objc_storeStrong((id *)&self->_dateFormat, 0);
  objc_storeStrong((id *)&self->_openFunctions, 0);
  objc_storeStrong((id *)&self->_openResultSets, 0);
}
