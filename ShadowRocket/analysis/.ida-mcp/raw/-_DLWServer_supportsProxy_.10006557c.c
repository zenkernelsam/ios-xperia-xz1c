// -[DLWServer supportsProxy] @ 0x10006557c
bool __cdecl -[DLWServer supportsProxy](DLWServer *self, SEL a2)
{
  return !-[DLWServer isSubscribe](self, "isSubscribe");
}
