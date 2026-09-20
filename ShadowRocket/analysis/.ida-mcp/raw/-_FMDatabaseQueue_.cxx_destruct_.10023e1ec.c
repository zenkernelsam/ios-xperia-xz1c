// -[FMDatabaseQueue .cxx_destruct] @ 0x10023e1ec
void __cdecl -[FMDatabaseQueue .cxx_destruct](FMDatabaseQueue *self, SEL a2)
{
  objc_storeStrong((id *)&self->_vfsName, 0);
  objc_storeStrong((id *)&self->_path, 0);
  objc_storeStrong((id *)&self->_db, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
