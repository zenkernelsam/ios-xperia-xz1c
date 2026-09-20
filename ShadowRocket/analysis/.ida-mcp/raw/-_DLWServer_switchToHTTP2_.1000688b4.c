// -[DLWServer switchToHTTP2] @ 0x1000688b4
void __cdecl -[DLWServer switchToHTTP2](DLWServer *self, SEL a2)
{
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFF3FFC | 0x8002;
  -[DLWServer setObfs:](self, "setObfs:", CFSTR("h2"));
}
