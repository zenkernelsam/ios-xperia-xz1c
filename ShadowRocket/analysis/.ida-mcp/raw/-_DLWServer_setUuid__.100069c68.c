// -[DLWServer setUuid:] @ 0x100069c68
void __cdecl -[DLWServer setUuid:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_uuid, a3);
}
