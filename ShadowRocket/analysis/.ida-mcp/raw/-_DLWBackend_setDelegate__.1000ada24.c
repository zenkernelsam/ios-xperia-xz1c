// -[DLWBackend setDelegate:] @ 0x1000ada24 size=0xc
void __cdecl -[DLWBackend setDelegate:](DLWBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_delegate, a3);
}