// -[DLWIdentityFile .cxx_destruct] @ 0x100191730
void __cdecl -[DLWIdentityFile .cxx_destruct](DLWIdentityFile *self, SEL a2)
{
  objc_storeStrong((id *)&self->_typeName, 0);
  objc_storeStrong((id *)&self->_password, 0);
  objc_storeStrong((id *)&self->_data, 0);
}
