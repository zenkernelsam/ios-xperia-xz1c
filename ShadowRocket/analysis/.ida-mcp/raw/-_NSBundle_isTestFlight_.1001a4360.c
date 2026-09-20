// -[NSBundle isTestFlight] @ 0x1001a4360
bool __cdecl -[NSBundle isTestFlight](NSBundle *self, SEL a2)
{
  return (void *)-[NSBundle distribution](self, "distribution") == (void *)1;
}
