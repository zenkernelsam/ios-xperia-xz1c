// -[DLWHTTP2MitmSession isClosed] @ 0x1000f0f4c size=0x1c
bool __cdecl -[DLWHTTP2MitmSession isClosed](DLWHTTP2MitmSession *self, SEL a2)
{
  return (void *)-[DLWHTTP2MitmSession state](self, "state") == (void *)2;
}