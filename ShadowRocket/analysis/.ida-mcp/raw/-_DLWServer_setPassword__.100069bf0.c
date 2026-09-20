// -[DLWServer setPassword:] @ 0x100069bf0
void __cdecl -[DLWServer setPassword:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_password, a3);
}
