// -[DLWDoqSocket maybeUpgrade] @ 0x1001cc688 size=0x44
void __cdecl -[DLWDoqSocket maybeUpgrade](DLWDoqSocket *self, SEL a2)
{
  -[DLWDoqSocket cleanup](self, "cleanup");
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
  self->flags = self->flags & 0xFFFFFE7F | 0x100;
}