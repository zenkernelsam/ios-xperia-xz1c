// -[DLWServerManager renamesOnConflict] @ 0x10006be18
bool __cdecl -[DLWServerManager renamesOnConflict](DLWServerManager *self, SEL a2)
{
  return -[DLWServerIndexManager renamesOnConflict](self->_indexManager, "renamesOnConflict");
}
