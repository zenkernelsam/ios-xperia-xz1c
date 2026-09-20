// -[NSBundle isAppStore] @ 0x1001a437c
bool __cdecl -[NSBundle isAppStore](NSBundle *self, SEL a2)
{
  return (void *)-[NSBundle distribution](self, "distribution") == (void *)2;
}
