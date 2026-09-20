// -[DLWConfigReader .cxx_destruct] @ 0x100107ae8
void __cdecl -[DLWConfigReader .cxx_destruct](DLWConfigReader *self, SEL a2)
{
  objc_storeStrong((id *)&self->_lock, 0);
  objc_storeStrong((id *)&self->_db, 0);
  objc_storeStrong((id *)&self->_path, 0);
}
