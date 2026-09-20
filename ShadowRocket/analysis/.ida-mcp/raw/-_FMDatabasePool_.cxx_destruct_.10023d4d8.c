// -[FMDatabasePool .cxx_destruct] @ 0x10023d4d8
void __cdecl -[FMDatabasePool .cxx_destruct](FMDatabasePool *self, SEL a2)
{
  objc_storeStrong((id *)&self->_vfsName, 0);
  objc_storeStrong((id *)&self->_path, 0);
  objc_storeStrong((id *)&self->_databaseOutPool, 0);
  objc_storeStrong((id *)&self->_databaseInPool, 0);
  objc_storeStrong((id *)&self->_lockQueue, 0);
}
