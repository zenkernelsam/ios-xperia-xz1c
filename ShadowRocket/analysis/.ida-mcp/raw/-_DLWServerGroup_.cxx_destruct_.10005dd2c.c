// -[DLWServerGroup .cxx_destruct] @ 0x10005dd2c
void __cdecl -[DLWServerGroup .cxx_destruct](DLWServerGroup *self, SEL a2)
{
  objc_storeStrong((id *)&self->_servers, 0);
  objc_storeStrong((id *)&self->_name, 0);
}
